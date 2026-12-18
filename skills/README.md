# Maya Agent Skills

This directory is the starter Maya Agent Skills library. Skills use the portable `SKILL.md` format. Maya Win-Manager reads a skill's frontmatter and instructions; it does not run scripts shipped with a skill.

Use the **Agent tools** control in Chat Defaults to manage skills and MCP connectors. A local skill folder must contain `SKILL.md`, and its folder name must match the `name` field. Importing copies `SKILL.md` and bounded text from `references/` into Maya Agent's per-user data and leaves the skill disabled; enable it separately from Agent tools. Maya Agent sees enabled skill descriptions first and reads instructions or references only when it calls the matching skill tool and the user approves.

## Included skills

| Folder | Use |
| --- | --- |
| `web-research` | Find and cite current, authoritative web sources. |
| `browser-mcp` | Use only browser actions actually advertised by an enabled MCP connector. |
| `maya-vision` | Analyze user-provided images through the selected Maya model when Vision is available. |
| `broker-media` | Use Maya Broker's media catalog and generation tools when enabled and ready. |

The catalog is local and curated. External browser/vision tools are discovered from the connected server's MCP schemas; importing a Skill never installs or starts an MCP server.

Skills are untrusted task guidance. They cannot grant tool permissions, expand network access, or authorize actions. Keep API keys and private data out of skill files.
