"""Run Maya's real HTTP server with a scripted CPU-only engine in an isolated fixture."""

import base64
from contextlib import nullcontext
import ctypes
from ctypes import wintypes
import hashlib
import json
import os
from pathlib import Path
import sys
import time

sys.dont_write_bytecode = True
job_name = os.environ.get("MAYA_FIXTURE_JOB")
kernel = ctypes.WinDLL("kernel32", use_last_error=True)
kernel.OpenJobObjectW.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.LPCWSTR)
kernel.OpenJobObjectW.restype = wintypes.HANDLE
kernel.IsProcessInJob.argtypes = (wintypes.HANDLE, wintypes.HANDLE, ctypes.POINTER(wintypes.BOOL))
kernel.GetCurrentProcess.restype = wintypes.HANDLE
kernel.CloseHandle.argtypes = (wintypes.HANDLE,)
job = kernel.OpenJobObjectW(0x0004, False, job_name) if job_name else None
contained = wintypes.BOOL(False)
verified = job and kernel.IsProcessInJob(kernel.GetCurrentProcess(), job, ctypes.byref(contained)) and contained.value
if job:
    kernel.CloseHandle(job)
if not verified:
    raise SystemExit("Fixture must run inside its private Windows job")
here = Path(__file__).resolve()
root = here.parent if here.name == "maya.py" else here.parent.parent
if not (root / "fixture.marker").is_file():
    raise SystemExit("Missing isolated fixture marker")
deadline = time.monotonic() + 15
while not (root.parent / "manager" / "normal.gate").exists() and time.monotonic() < deadline:
    time.sleep(0.05)
if not (root.parent / "manager" / "normal.gate").exists():
    raise SystemExit("Fixture job was not established")
source = Path((root / "source-root.txt").read_text(encoding="utf-8"))
sys.path.insert(0, str(source))
sys.path.append(str(source / ".venv" / "Lib" / "site-packages"))
from serve import server

# The upstream startup normally cleans old temporary pictures and checks for
# deleted models. Neither operation belongs to an isolated test.
server.ROOT = root
server.clean_stale_picture_dirs = lambda: 0
server.Service.finish_delete = lambda self: None
server.Service.start_telemetry = lambda self: None
server.savings.ledger_path = lambda *args, **kwargs: None
server.MockEngine.ended = False
server.MockEngine.alive = lambda self: not self.ended
server.MockEngine.close = lambda self: setattr(self, "ended", True)
server.MockEngine.restart = lambda self: setattr(self, "ended", False)
original_generate = server.MockEngine.generate
original_serve = server.serve


class FixtureVision:
    """Record the supplied pixels without claiming to perform real vision inference."""

    owed = False
    dir = root / "vision-fixture"

    def __init__(self):
        self.dir.mkdir(exist_ok=True)

    def active(self):
        return nullcontext()

    def encode(self, source):
        prefix, encoded = source.split(",", 1)
        if prefix != "data:image/png;base64":
            raise ValueError("Fixture vision expects a PNG data URL")
        pixels = base64.b64decode(encoded, validate=True)
        if not pixels.startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError("Invalid fixture PNG")
        digest = hashlib.sha256(pixels).hexdigest()
        path = self.dir / (digest + ".png")
        try:
            with path.open("xb") as output:
                output.write(pixels)
        except FileExistsError:
            if path.read_bytes() != pixels:
                raise ValueError("Fixture vision hash mismatch") from None
        return path, 1

    def close(self):
        pass


def serve_with_fixture_vision(service, *args, **kwargs):
    service.vision = FixtureVision()
    return original_serve(service, *args, **kwargs)


server.serve = serve_with_fixture_vision


def record_continuation(self, ids, *args, **kwargs):
    prompt = self.tok.decode(ids)
    if kwargs.get("embeddings") and "Inspect this generated image." in prompt:
        yield from self.tok.encode("</think>\n\nFixture vision received the PNG.", parse_special=True)
        yield from self.tok.encode(server.IM_END, parse_special=True)
        return
    if "Media artifact created:" in prompt:
        evidence = {"user_prompt": "Generate the fixture image." in prompt,
                    "media_result": "Media artifact created:" in prompt}
        (root.parent / "manager" / "agent-continuation.json").write_text(json.dumps(evidence), encoding="utf-8")
    yield from original_generate(self, ids, *args, **kwargs)


server.MockEngine.generate = record_continuation
os.environ["MAYA_SERVER_LOG"] = "0"
os.environ["MAYA_SAVINGS_PATH"] = "off"
os.environ.pop("MAYA_API_KEY", None)

args = sys.argv[1:]
if "--engine" in args:
    args[args.index("--engine") + 1] = "mock"
else:
    args += ["--engine", "mock"]
if "--host" not in args or args[args.index("--host") + 1] != "127.0.0.1":
    raise SystemExit("Fixture must bind loopback")
if "--config" not in args or Path(args[args.index("--config") + 1]).resolve().parent not in (
    root, root.parent / "manager" / "Broker" / "runtime"
):
    raise SystemExit("Fixture must use an isolated profile")
real_media = os.environ.get("MAYA_FIXTURE_REAL_MEDIA") == "1"
model = ({"recipe": "sd1-checkpoint", "models": {"model": "checkpoints/v1-5-pruned-emaonly.safetensors"}}
         if real_media else {"recipe": "fixture", "models": {"model": "fixture.safetensors"}})
size, steps = (256, "<parameter=steps>\n2\n</parameter>\n") if real_media else (64, "")
call = (
    "</think>\n\n<tool_call>\n<function=maya_broker__media_generation>\n"
    "<parameter=mode>\nimage\n</parameter>\n"
    "<parameter=prompt>\nfixture image\n</parameter>\n"
    f"<parameter=model>\n{json.dumps(model)}\n</parameter>\n"
    f"<parameter=width>\n{size}\n</parameter>\n<parameter=height>\n{size}\n</parameter>\n{steps}"
    "</function>\n</tool_call>"
)
args += ["--tokenizer", str(root / "no-tokenizer"), "--script", call,
         "--script", "</think>\n\nFixture handoff completed."]
sys.argv = [str(here), *args]
raise SystemExit(server.main())
