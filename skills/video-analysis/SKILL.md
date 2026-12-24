---
name: video-analysis
description: Analyze a local video or a video attached in chat by sampling timestamped frames with FFmpeg and inspecting them with vision.
---
# Video Analysis

When a user attaches a video, inspect the supplied timestamped frames. Describe only what is visible and cite timestamps. The frames are a sample, so avoid claiming that an event did not occur between them.

For a video in the selected workspace, use `workspace_video_frames` with its relative path. Start with six frames. Use `start_seconds` and `end_seconds` to inspect a shorter interval when more detail is needed. The tool requires local FFmpeg and ffprobe and a vision-capable model.

Visual sampling does not analyze audio. If speech matters, use an available transcription tool with an appropriate audio file. Report unavailable tools or unclear frames honestly.
