package org.danielmarius.maya;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.os.Bundle;
import android.view.accessibility.AccessibilityNodeInfo;
import android.widget.Button;
import android.widget.EditText;
import org.json.JSONObject;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.lang.reflect.Field;
import java.net.Socket;
import java.nio.charset.StandardCharsets;

// Test-only instrumentation in a separate application ID. No production entry point.
public final class DeviceProof extends Instrumentation {
    private int controlPort;
    private volatile String selected = "";
    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        controlPort = Integer.parseInt(args.getString("controlPort", "0"));
        start();
    }
    private static void check(boolean ok, String message) { if (!ok) throw new AssertionError(message); }
    private static JSONObject op(String operation) throws Exception { return new JSONObject().put("op", operation); }
    private static Object field(Object target, String name) throws Exception {
        Field f = target.getClass().getDeclaredField(name); f.setAccessible(true); return f.get(target);
    }
    private void waitFor(Check test, String message) throws Exception {
        long end = android.os.SystemClock.elapsedRealtime() + 20000;
        while (android.os.SystemClock.elapsedRealtime() < end) {
            waitForIdleSync();
            if (test.ok()) return;
            Thread.sleep(200);
        }
        throw new AssertionError(message);
    }
    interface Check { boolean ok() throws Exception; }
    @Override public void onStart() {
        Bundle result = new Bundle();
        try {
            check(controlPort > 0, "Missing test control port.");
            JSONObject details;
            try (Socket socket = new Socket("127.0.0.1", controlPort)) {
                socket.setSoTimeout(10000);
                details = new JSONObject(new BufferedReader(new InputStreamReader(socket.getInputStream(), StandardCharsets.UTF_8)).readLine());
            }
            Connection connection = new Connection(getTargetContext());
            connection.endpoint("127.0.0.1", 28766, details.getString("fingerprint"));
            connection.token = connection.request(op("pair").put("code", details.getString("code"))).getString("token");
            connection.save();
            Connection restored = new Connection(getTargetContext()); restored.load();
            check(!restored.token.isEmpty() && restored.token.equals(connection.token), "Android Keystore restore failed.");
            check(restored.request(op("list")).getJSONArray("chats").length() > 0, "Chat list failed.");
            JSONObject history = restored.request(op("history").put("id", "fixture"));
            JSONObject message = history.getJSONArray("messages").getJSONObject(1);
            check(message.getLong("text_size") > 48000, "Long fixture message missing.");
            JSONObject page = restored.request(op("text_page").put("id", "fixture").put("index", 1)
                .put("text_size", message.getLong("text_size")).put("reasoning_size", message.getLong("reasoning_size"))
                .put("text_offset", 0).put("reasoning_offset", 0));
            long first = page.getLong("text_offset");
            JSONObject more = restored.request(op("text_page").put("id", "fixture").put("index", 1)
                .put("text_size", message.getLong("text_size")).put("reasoning_size", message.getLong("reasoning_size"))
                .put("text_offset", first).put("reasoning_offset", page.getLong("reasoning_offset"))
                .put("revision", page.getString("revision")));
            check(more.getLong("text_offset") > first, "Text pagination did not advance.");
            byte[] pcm = new byte[16000];
            String wav = android.util.Base64.encodeToString(MainActivity.wav(pcm), android.util.Base64.NO_WRAP);
            JSONObject transcript = restored.request(op("transcribe").put("audio", wav));
            check("Fixture transcription".equals(transcript.optString("text")), "Audio bridge failed.");
            Intent intent = new Intent(getTargetContext(), MainActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            Activity activity = startActivitySync(intent);
            waitFor(() -> !((String)field(activity, "selected")).isEmpty(), "Chat did not load in the Android UI.");
            runOnMainSync(() -> {
                try {
                    ((EditText)field(activity, "input")).setText("Device proof message");
                    ((Button)field(activity, "send")).performClick();
                } catch (Exception e) { throw new RuntimeException(e); }
            });
            waitFor(() -> ((EditText)field(activity, "input")).length() == 0, "Android send did not finish.");
            check(restored.request(op("history").put("id", "fixture")).getString("proof").equals("sent"), "Send did not reach the bridge.");
            runOnMainSync(() -> {
                try {
                    java.lang.reflect.Method method = MainActivity.class.getDeclaredMethod("fullMessage", String.class, int.class, long.class, long.class);
                    method.setAccessible(true); method.invoke(activity, "fixture", 1, message.getLong("text_size"), message.getLong("reasoning_size"));
                } catch (Exception e) { throw new RuntimeException(e); }
            });
            waitFor(() -> {
                AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
                if (root == null) return false;
                for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText("Next"))
                    if (node.isEnabled() && node.isClickable()) return node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
                return false;
            }, "Full message navigation did not work.");
            runOnMainSync(activity::finish);
            result.putString("proof", "PASS: Android Keystore, pinned TLS, chat UI, text pages, audio bridge");
            finish(Activity.RESULT_OK, result);
        } catch (Throwable e) {
            result.putString("proof", "FAIL: " + e.getClass().getSimpleName() + ": " + e.getMessage());
            finish(Activity.RESULT_CANCELED, result);
        }
    }
}
