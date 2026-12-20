# Companion Rev 14 investigation

## Conversation

The previous companion used Windows SAPI voices. The new optional Kokoro v0.19
English voice runs locally on the CPU through sherpa-onnx. It speaks completed
sentences while the answer streams. Windows speech remains the fallback when
the optional runtime is absent. The model stays loaded after first use, so
subsequent sentences avoid the initial model load. New companion chats request
low reasoning effort and conversational wording. Model latency still depends
on the active Maya model, context and workload.

Use the voice button in the companion chat to start or end an opt-in conversation.
Drag the character to place it. Its monitor and position are saved and restored
on the next launch, with a fallback to the primary display if it is disconnected.
Whisper transcribes after a pause. Listening resumes after the answer and speech
finish. This is turn-taking, with no acoustic echo cancellation or automatic
barge-in. End voice interrupts playback. Configure Whisper in Chat defaults or
place the existing runtime at `WinManager/runtime/whisper-b5907`.

Install the optional voice with `tools/install-companion-voice.ps1`. The script
downloads pinned, SHA-256-verified releases into a new staging directory, then
installs under `runtime/voice/kokoro-v1`. Existing destinations are preserved.
Staging is retained for inspection. Restart only Win-Manager to pick it up.
Kokoro and sherpa-onnx documentation are linked in the project documentation.

## Graphics and memory

The supplied Task Manager screenshot identifies Intel as GPU 0 and NVIDIA as
GPU 1. NVIDIA shows 15.1/16.0 GB dedicated and 62.3/63.9 GB shared, while Intel
shows 0.4/63.9 GB shared. The 63.9 GB is a Windows shared-memory budget, not
extra VRAM. Shared GPU allocations use system RAM, and can overlap with the
system-memory figures. Do not add these figures to infer physical consumption.
WDDM reports allocations per adapter. An idle 3D graph does not establish
whether CUDA is active. The NVIDIA utility can enumerate the same adapter as
index 0 under its own numbering.

The live Maya process had about 93.15 GiB working set and 116.75 GiB private
bytes. Windows GPU process counters attributed about 14.31 GiB dedicated and
62.24 GiB shared to it. These are different accounting views. Private bytes
measure committed private virtual memory and do not imply all pages are resident.
Shared allocations alone do not prove all model weights are actively computed on
the GPU or that decode is faster. Windows had limited physical headroom during
the screenshot. Avoid increasing the warm cap without a controlled test.

Microsoft explains WDDM accounting in
[GPUs in Task Manager](https://devblogs.microsoft.com/directx/gpus-in-the-task-manager/).

## ChatGPT closure

The inspected Application Error and Windows Error Reporting events contained
MayaNative crashes on December 16–17. The bounded 14-day search found no matching
ChatGPT application crash event or System resource-exhaustion event 2004.
ChatGPT was running during inspection. High memory pressure could contribute
to a process termination, but these records do not establish that it caused
the reported closure. A timestamp and corresponding Windows Error Reporting
record or crash dump would help distinguish a crash, update, user exit or
external termination. No ChatGPT or Windows process was stopped.

## Validation

The local Kokoro smoke test generated 3.86 seconds of speech in 1.71 seconds
after a 0.83 second model load on this PC. Timings are a single sample.
The native suite covers endpointing, speech cleanup, chat metadata, rendering
fixtures and private desktop behavior. Physical microphone capture, audible
quality, perceived responsiveness and exact on-screen motion require a person
at the PC. The sprite uses a fixed-anchor 2D joint deformation, so it cannot
produce new full-body poses from a single portrait.
