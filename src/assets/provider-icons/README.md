# Maya provider icons

The DeepSeek, Qwen, GLM/Z.ai, MiniMax and Hy4 marks follow Project Maya's `serve/web/lib.js` mapping and use the same `web/logo-*.svg` artwork. The native PNGs are the matching raster assets used by the x64 Win-Manager resources.

Maya's current web mapping has no mark for the newer Ling and Inkling catalog families. Win-Manager uses the publishers' own marks for those entries:

- `logo-inclusionai.png`: InclusionAI's official favicon, used for Ling. Source: https://www.inclusion-ai.org/zh/img/favicon.png
- `logo-thinkingmachines.png`: Thinking Machines Lab's official GitHub organization avatar, used for Inkling. Source: https://github.com/thinking-machines-lab

These marks are used only to identify model publishers; their names and marks remain their respective owners' trademarks. Unknown providers keep a neutral generic mark rather than fabricated initials.

The Maya-matched SVGs are from LobeHub's `lobe-icons` 1.98.0 collection and are kept unchanged. The PNGs are embedded as native Win32 icon resources; the shipped application has no browser or rasterizer dependency.

Upstream: https://github.com/lobehub/lobe-icons

Copyright (c) 2023 LobeHub. See [LICENSE.txt](LICENSE.txt).
