package org.danielmarius.maya;

import android.app.Activity;
import android.app.Instrumentation;
import android.os.Bundle;
import android.os.SystemClock;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

/** Runs against the installed target app and its existing authenticated pairing. */
public final class MobileAcceptance extends Instrumentation {
    private static JSONObject request(Connection c, String op) throws Exception {
        return request(c, new JSONObject().put("op", op));
    }
    private static JSONObject request(Connection c, JSONObject body) throws Exception {
        JSONObject reply = c.request(body, 20000);
        if (reply.has("error")) throw new IllegalStateException("Manager rejected " + body.optString("op"));
        return reply;
    }
    private boolean diagnosticsOnly;
    @Override public void onCreate(Bundle arguments) {
        super.onCreate(arguments);
        diagnosticsOnly = arguments != null && arguments.getBoolean("diagnostics_only", false);
        start();
    }
    @Override public void onStart() {
        Bundle report = new Bundle();
        try {
            Diagnostics diagnostics = new Diagnostics(getTargetContext());
            diagnostics.event("acceptance", "redaction_test", 0, new IOException("private-test-marker"));
            ByteArrayOutputStream log = new ByteArrayOutputStream();
            diagnostics.export(log, "acceptance");
            String exported = new String(log.toByteArray(), StandardCharsets.UTF_8);
            if (!exported.contains("redaction_test") || !exported.contains("IOException") || exported.contains("private-test-marker"))
                throw new IllegalStateException("Diagnostic persistence or redaction failed");
            report.putString("diagnostics_export_bytes", String.valueOf(log.size()));
            if (diagnosticsOnly) { finish(Activity.RESULT_OK, report); return; }
            Connection connection = new Connection(getTargetContext());
            connection.load();
            if (connection.token.isEmpty()) throw new IllegalStateException("No saved pairing");
            JSONObject list = request(connection, "list");
            report.putString("authenticated", String.valueOf(list.has("chats")));
            String chat = request(connection, "new").getString("id");
            long start = SystemClock.elapsedRealtime();
            JSONObject sent = request(connection, new JSONObject().put("op", "send").put("id", chat)
                .put("text", "Reply with the numbers 1 to 25 in order.").put("image", ""));
            report.putString("send_ack_ms", String.valueOf(SystemClock.elapsedRealtime() - start));
            JSONObject history = sent.optJSONObject("history"), live = null;
            long deadline = start + 90000;
            while (SystemClock.elapsedRealtime() < deadline) {
                if (history == null) history = request(connection, new JSONObject().put("op", "history").put("id", chat));
                org.json.JSONArray messages = history.getJSONArray("messages");
                if (messages.length() > 0) {
                    JSONObject last = messages.getJSONObject(messages.length() - 1);
                    if (last.optBoolean("live")) { live = last; break; }
                }
                SystemClock.sleep(250);
                history = null;
            }
            if (live == null) throw new IllegalStateException("Live response not observed");
            int index = live.getInt("index");
            long run = history.getLong("run");
            JSONObject payload = new JSONObject().put("op", "stream").put("id", chat).put("run", run)
                .put("index", index).put("text_offset", live.optString("text").getBytes(StandardCharsets.UTF_8).length)
                .put("reasoning_offset", live.optString("reasoning").getBytes(StandardCharsets.UTF_8).length);
            final int[] frames = {0}, changes = {0}, chars = {0};
            final long[] first = {-1};
            PinnedHttps.TurnStream stream = new PinnedHttps.TurnStream();
            stream.read(connection.host, connection.port, connection.pin, connection.token, payload.toString(), line -> {
                StreamFrame frame = new StreamFrame(line);
                frames[0]++;
                if (!frame.text.isEmpty() || !frame.reasoning.isEmpty()) {
                    changes[0]++; chars[0] += frame.text.length() + frame.reasoning.length();
                    if (first[0] < 0) first[0] = SystemClock.elapsedRealtime() - start;
                }
                if (SystemClock.elapsedRealtime() > deadline) throw new java.io.IOException("Test deadline exceeded");
                return frame.done;
            });
            if (changes[0] == 0) throw new IllegalStateException("No incremental content observed");
            report.putString("frames", String.valueOf(frames[0]));
            report.putString("content_frames", String.valueOf(changes[0]));
            report.putString("characters", String.valueOf(chars[0]));
            report.putString("first_content_ms", String.valueOf(first[0]));
            finish(Activity.RESULT_OK, report);
        } catch (Throwable error) {
            report.putString("failure", error.getClass().getSimpleName() + ": " +
                (error instanceof IllegalStateException ? error.getMessage() : "See diagnostics"));
            finish(Activity.RESULT_CANCELED, report);
        }
    }
}
