# Broker and gallery

Maya + Broker is optional. Maya-only mode remains the ordinary startup mode. On the Broker page run preflight, select the desired mode and wait for the transition to complete. Avoid switching while the engine is busy.

Broker uses the Maya runtime and compatible local media models. Configure Hugging Face accounts in Broker if a repository requires access. Tokens are stored in Windows Credential Manager. Download only files compatible with the selected media backend, and check disk space first. A safetensors extension alone does not establish compatibility.

The Broker can unload Maya's model for a media job and reload the prior profile afterwards. Saved KV reuse depends on Maya and the model. In-flight server context may be rebuilt, and ablated DeepSeek requests can skip saved slots. Keep conversation history available for replay.

Generated artifacts appear in Gallery. Open an image or video, or attach a supported image to Chat for a vision-capable model. During a Maya MCP tool call, the tool result carries text; attach a gallery image in a subsequent turn to send its pixels directly.
