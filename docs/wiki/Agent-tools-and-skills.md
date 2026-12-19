# Agent, tools and skills

Maya Agent is the native C++ harness inside Win-Manager. It sends inference requests to the selected Maya model and runs enabled tools through the Manager's tool loop. No separate DeepSeek Harness or Hermes installation is required.

## Tools

Open Settings > Chat defaults and inspect the Agent catalog. Built-in web search, fetch, weather, image search and the private browser are available through the web tools. The browser needs WebView2. Web providers can fail or impose limits, and browser support for dynamic sites is limited.

Workspace tools list, search and read a selected folder. Editing, creating and running commands require approval. Windows application controls are opt-in and ask before interacting. Vision attachments require Maya Vision. Broker media tools require an enabled Broker.

## External connectors and skills

Use the MCP configuration controls to import a trusted stdio or Streamable HTTP server. Inspect its tools and enable it explicitly. A server may require its own runtime. Tools use the configured approval policy.

Import a local SKILL.md folder in the Agent catalog and enable the skill. The importer reads bounded instruction and reference text. It does not execute imported scripts. The repository includes starter skills for research, browser use, vision and Broker media.

The catalog and skills will grow through Dev and Beta releases before promotion to Main. Availability depends on the version and enabled tools.
# Maya Vision

In Plugins and skills, use the Maya Vision card to allow or block image and video attachments in Maya Agent. The selected Maya model must also support the attachment type. This switch does not change Maya Engine or Maya-only chat.

# Public catalog tools

The GitHub and Hugging Face plugin provides 31 read-only tools. Each tool has its own switch in Plugins and skills. Both the plugin and the tool must be enabled for Maya Agent to receive that tool. Settings shows the tool's purpose. Tool permissions for other plugins remain unchanged.
