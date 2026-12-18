# Pages and controls

## Header and sidebar

The header shows the selected profile, connection status, Maya and Manager versions, context and Vision availability. Start, Stop, Restart and Update control Maya. Compact changes the window layout. The mode switch selects Maya only or Maya + Broker. A model change takes effect after a controlled restart. The sidebar opens each page and can collapse.

## Chat

Create or select a conversation, choose the model and reasoning level, then enter a message in the composer. Attach images or files with the attachment control. Streaming answers, tool activity and expandable thoughts appear in the conversation. Vision requires an enabled vision-capable model. Select the latest-message control to return to the bottom. Chat history is stored locally.

## Monitor

Inspect live throughput, prefill, context, GPU and memory information, expert placement and recent requests. The Broker card shows its status when enabled. The page reads the running Maya API and can be unavailable while the engine is stopped or updating.

## Models

Browse installed profiles and the Maya catalog. Open a card for details, size and source. Download supported models with enough disk space, then select Switch to load a prepared profile. Switching can interrupt inference. Profiles and weights remain under the selected Maya root.

## Settings

General settings configure the Maya endpoint, context and Windows behavior. Save changes explicitly. Some engine settings take effect at the next restart. Use the Settings navigation group to open the following pages.

### Usage

Review token usage, request sources, estimated savings and pricing. Set model prices or restore the built-in values to change estimates. Usage depends on the data Maya reports.

### Chat defaults

Set reasoning, context and sampling defaults, Agent tool options and approval behavior. Open the Agent catalog to inspect built-in tools, imported skills and configured connectors.

### Connect your tools

Configure the local Maya API endpoint and optional API-key override. The key is stored in Windows Credential Manager. Use the displayed endpoint with compatible clients. Configure MCP servers only when you trust their code and permissions.

### Data

Inspect local data controls and manage conversation data. Review a destructive action before confirming it. Model weights live in the Maya installation and are managed separately.

## Broker

Run preflight before enabling Maya + Broker. Manage Hugging Face accounts and compatible media assets, inspect the gallery and attach an artifact to Chat. See [Broker and gallery](Broker-and-gallery).

## About and updates

See project credits, release notes, installed versions and update status. Choose Main, Beta or Dev for Manager updates. The selected channel may have no published release. The Manager verifies download hashes and requires a trusted local signature before opening an installer.
