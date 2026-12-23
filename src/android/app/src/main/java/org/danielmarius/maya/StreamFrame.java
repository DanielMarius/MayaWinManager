package org.danielmarius.maya;

import org.json.JSONObject;

final class StreamFrame {
    final String text, reasoning, stage;
    final boolean done, approvalPending;
    StreamFrame(String json) throws Exception {
        JSONObject o = new JSONObject(json);
        if (o.has("error")) throw new java.io.IOException("Stream position changed.");
        text = o.getString("text"); reasoning = o.getString("reasoning");
        stage = o.optString("stage", ""); done = o.getBoolean("done");
        approvalPending = o.optBoolean("approval_pending", false);
    }
}
