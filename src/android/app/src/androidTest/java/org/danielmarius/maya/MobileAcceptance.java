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
    private boolean diagnosticsOnly, probeOnly;
    private static boolean hasRunningChat(JSONObject list) throws Exception {
        org.json.JSONArray chats = list.getJSONArray("chats");
        for (int i = 0; i < chats.length(); i++) if (chats.getJSONObject(i).optBoolean("running")) return true;
        return false;
    }
    @Override public void onCreate(Bundle arguments) {
        super.onCreate(arguments);
        // Instrumentation shell arguments arrive as strings.
        diagnosticsOnly = arguments != null && "true".equalsIgnoreCase(arguments.getString("diagnostics_only"));
        probeOnly = arguments != null && "true".equalsIgnoreCase(arguments.getString("probe_only"));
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
            if (!"java_crash".equals(MayaApplication.exitOutcome(android.app.ApplicationExitInfo.REASON_CRASH)) ||
                !"native_crash".equals(MayaApplication.exitOutcome(android.app.ApplicationExitInfo.REASON_CRASH_NATIVE)) ||
                !"anr".equals(MayaApplication.exitOutcome(android.app.ApplicationExitInfo.REASON_ANR)) ||
                !MayaApplication.exitOutcome(android.app.ApplicationExitInfo.REASON_USER_REQUESTED).isEmpty())
                throw new IllegalStateException("Process exit classification failed");
            if (diagnosticsOnly) { finish(Activity.RESULT_OK, report); return; }
            Connection connection = new Connection(getTargetContext());
            connection.load();
            if (connection.token.isEmpty()) throw new IllegalStateException("No saved pairing");
            // An invalid credential is rejected without changing the saved pairing.
            Connection invalid = new Connection(getTargetContext());
            invalid.endpoint(connection.host, connection.port, connection.pin);
            invalid.token = "invalid-acceptance-credential";
            boolean rejected = false;
            try { invalid.request(new JSONObject().put("op", "list"), 5000); }
            catch (PinnedHttps.HttpFailure error) { rejected = error.status == 401; }
            if (!rejected) throw new IllegalStateException("Invalid credentials were not rejected");
            log.reset(); diagnostics.export(log, "acceptance");
            exported = new String(log.toByteArray(), StandardCharsets.UTF_8);
            if (!exported.contains("\"http_status\":401") || exported.contains(invalid.token))
                throw new IllegalStateException("HTTP diagnostics or credential redaction failed");
            report.putString("http_error_redacted", "true");
            JSONObject list = request(connection, "list");
            report.putString("authenticated", String.valueOf(list.has("chats")));
            if (probeOnly) {
                report.putString("running_chat", String.valueOf(hasRunningChat(list)));
                finish(Activity.RESULT_OK, report); return;
            }
            // Avoid interfering with an existing desktop or mobile response.
            long idleDeadline = SystemClock.elapsedRealtime() + 120000;
            while (hasRunningChat(list) && SystemClock.elapsedRealtime() < idleDeadline) {
                SystemClock.sleep(1000);
                list = request(connection, "list");
            }
            if (hasRunningChat(list)) throw new IllegalStateException("Manager is still answering; test deferred");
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
            boolean completed = stream.read(connection.host, connection.port, connection.pin, connection.token, payload.toString(), line -> {
                StreamFrame frame = new StreamFrame(line);
                frames[0]++;
                if (!frame.text.isEmpty() || !frame.reasoning.isEmpty()) {
                    changes[0]++; chars[0] += frame.text.length() + frame.reasoning.length();
                    if (first[0] < 0) first[0] = SystemClock.elapsedRealtime() - start;
                }
                if (SystemClock.elapsedRealtime() > deadline) throw new java.io.IOException("Test deadline exceeded");
                return frame.done;
            });
            if (!completed || stream.httpStatus != 200 || changes[0] == 0)
                throw new IllegalStateException("No completed incremental stream observed");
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
