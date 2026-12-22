"""Isolated, CPU-only Maya API fixture for the native agent integration test.

The caller owns this process and its job. Do not run Maya's normal main(),
which manages existing installations, saved answers, and temporary files.
"""

import os
import sys
import threading
from pathlib import Path


def main():
    root, output, port = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), int(sys.argv[3])
    if not output.is_dir() or not (root / "serve" / "server.py").is_file():
        raise ValueError("Invalid fixture paths")
    if not os.environ.get("MAYA_TEST_KEY") or not 1 <= port <= 65535:
        raise ValueError("A private test key and port are required")
    sys.dont_write_bytecode = True
    sys.path[:0] = [str(root), str(root / ".venv" / "Lib" / "site-packages")]
    from serve.server import ChatTemplate, Server, Service, StrataEngine, make_handler
    from serve.qwen4_tokenizer import load_tokenizer

    model = root / "models" / "Qwen4-35B-A3B" / "Qwen4-35B-A3B-FITQ-4.0bpw" / "model.fitq"
    tokenizer = root / "models" / "Qwen4-35B-A3B" / "maya-qwen4moe" / "tokenizer"
    engine_path = root / "build" / "maya-qwen4moe.exe"
    if not model.is_file() or not engine_path.is_file() or not (tokenizer / "chat_template.jinja").is_file():
        raise FileNotFoundError("The local Qwen4 model, engine or tokenizer is missing")
    env = dict(os.environ)
    env.pop("MAYA_TEST_KEY", None)
    env.update(MAYA_Q4_SLOT_KEEP="0", CUDA_VISIBLE_DEVICES="-1", HIP_VISIBLE_DEVICES="-1")
    args = ["--model", str(model), "--max-context", "4096", "--kv", "f16", "--backend", "cpu",
            "--drafting", "off", "--ignore-cal", "--cpu-threads", "2", "--prompt-cache", "0"]
    log = output / "engine.log"
    if log.exists():
        raise FileExistsError(log)
    engine = StrataEngine(str(engine_path), args, cwd=str(output), log=str(log), env=env)
    try:
        tok = load_tokenizer(tokenizer)
        service = Service(engine, tok, ChatTemplate(tokenizer / "chat_template.jinja"), model_name="qwen4-local-test")
        service.api_key = os.environ["MAYA_TEST_KEY"]
        with Server(("127.0.0.1", port), make_handler(service)) as server:
            service.listen = ("127.0.0.1", port)
            server.response_service = service

            def stop_when_parent_closes_input():
                sys.stdin.buffer.read()
                server.shutdown()

            threading.Thread(target=stop_when_parent_closes_input, daemon=True).start()
            print("READY isolated Qwen4 CPU fixture", flush=True)
            server.serve_forever(poll_interval=0.25)
    finally:
        engine.close()


if __name__ == "__main__":
    main()
