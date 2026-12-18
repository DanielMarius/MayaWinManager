---
name: maya-vision
description: Analyze images supplied by the user with Maya's selected vision-capable model, and state limits when vision is unavailable.
---

# Maya Vision

Use the image the user attached or selected. Confirm that Maya reports image input enabled and that the selected model accepts images before claiming to have inspected it.

Describe visible evidence first. For OCR, quote only text that is legible and mark uncertain characters instead of guessing. For video, do not claim frame-by-frame inspection unless the current API or an approved tool actually supplied those frames.

An external MCP vision tool is optional. Use it only when its schema is currently exposed by an enabled connector and the user asks for that analysis. The Maya Agent tool-approval step still applies.
