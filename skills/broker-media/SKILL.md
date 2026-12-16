---
name: broker-media
description: Use Maya Broker's media catalog and generation tools when the user requests an image or video artifact.
---

# Maya Broker media

When Broker tools are exposed and ready, inspect `media_catalog` first and use only the exact recipe and file IDs it returns. A `.safetensors` filename alone does not prove that a file is compatible with a recipe.

Request `media_generation` only for an artifact the user asked to create. The approval prompt describes the handoff: Broker may unload and reload Maya. Maya Win-Manager retains chat history, but active KV is not snapshotted; the model prompt is prepared again after the handoff.

After generation, report the actual artifact and gallery result. A still image is attached to Maya's next turn only when the current model supports images and Maya Vision is enabled. A video remains a gallery artifact unless an approved vision-review result is returned.
