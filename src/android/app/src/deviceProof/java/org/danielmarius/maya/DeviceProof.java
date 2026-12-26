package org.danielmarius.maya;

import android.Manifest;
import android.app.Activity;
import android.app.Instrumentation;
import android.content.Intent;
import android.os.Bundle;
import android.view.accessibility.AccessibilityNodeInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ScrollView;
import android.widget.LinearLayout;
import org.json.JSONObject;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.lang.reflect.Field;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.atomic.AtomicBoolean;

// Test-only instrumentation in a separate application ID. No production entry point.
public final class DeviceProof extends Instrumentation {
    private int controlPort;
    private String audioFixture;
    private volatile String phase = "startup";
    private volatile String selected = "";
    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        controlPort = Integer.parseInt(args.getString("controlPort", "0"));
        audioFixture = args.getString("audioFixture", "");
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
    private void openPairing(Activity activity) throws Exception {
        runOnMainSync(() -> {
            try {
                java.lang.reflect.Method method = MainActivity.class.getDeclaredMethod("pairing");
                method.setAccessible(true); method.invoke(activity);
            } catch (Exception e) { throw new RuntimeException(e); }
        });
    }
    private void fillPairing(String... values) throws Exception {
        waitFor(() -> {
            AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
            if (root == null) return false;
            java.util.ArrayList<AccessibilityNodeInfo> fields = new java.util.ArrayList<>();
            collectFields(root, fields);
            if (fields.size() != values.length) return false;
            for (int i = 0; i < values.length; i++) {
                Bundle args = new Bundle();
                args.putCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE, values[i]);
                if (!fields.get(i).performAction(AccessibilityNodeInfo.ACTION_SET_TEXT, args)) return false;
            }
            for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText("Pair"))
                if (node.isClickable() && node.isEnabled()) return node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
            return false;
        }, "Pairing dialog could not be filled.");
    }
    private void scanPairingQr() throws Exception {
        getUiAutomation().grantRuntimePermission(getTargetContext().getPackageName(), Manifest.permission.CAMERA);
        waitFor(() -> {
            AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
            if (root == null) return false;
            for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText("Scan QR"))
                if (node.isClickable() && node.isEnabled()) return node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
            return false;
        }, "The Scan QR button was unavailable.");
    }
    private void screenshot(String name) throws Exception {
        android.graphics.Bitmap image = getUiAutomation().takeScreenshot();
        if (image == null) return;
        try (java.io.FileOutputStream out = getTargetContext().openFileOutput(name, 0)) {
            image.compress(android.graphics.Bitmap.CompressFormat.PNG, 100, out);
        } finally { image.recycle(); }
    }
    private void collectFields(AccessibilityNodeInfo node, java.util.ArrayList<AccessibilityNodeInfo> fields) {
        if ("android.widget.EditText".contentEquals(node.getClassName())) fields.add(node);
        for (int i = 0; i < node.getChildCount(); i++) {
            AccessibilityNodeInfo child = node.getChild(i);
            if (child != null) collectFields(child, fields);
        }
    }
    private static Button findButton(android.view.View view, String text) {
        if (view instanceof Button && text.contentEquals(((Button)view).getText())) return (Button)view;
        if (view instanceof android.view.ViewGroup) {
            android.view.ViewGroup group = (android.view.ViewGroup)view;
            for (int i = 0; i < group.getChildCount(); i++) {
                Button result = findButton(group.getChildAt(i), text); if (result != null) return result;
            }
        }
        return null;
    }
    private void click(Activity activity, String text) {
        runOnMainSync(() -> {
            Button b = findButton(activity.getWindow().getDecorView(), text);
            check(b != null && b.isEnabled(), "Missing or disabled button: " + text); b.performClick();
        });
    }
    private void draft(Activity activity, String text) throws Exception {
        runOnMainSync(() -> {
            try { ((EditText)field(activity, "input")).setText(text); }
            catch (Exception e) { throw new RuntimeException(e); }
        });
    }
    private void editDialog(String value) throws Exception {
        waitFor(() -> {
            AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
            if (root == null) return false;
            java.util.ArrayList<AccessibilityNodeInfo> fields = new java.util.ArrayList<>(); collectFields(root, fields);
            if (fields.isEmpty()) return false;
            Bundle args = new Bundle(); args.putCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE, value);
            if (!fields.get(0).performAction(AccessibilityNodeInfo.ACTION_SET_TEXT, args)) return false;
            for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText("Save"))
                if (node.isClickable() && node.isEnabled()) return node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
            return false;
        }, "Follow-up edit dialog failed.");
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
            Intent intent = new Intent(getTargetContext(), MainActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            Activity activity = startActivitySync(intent);
            waitFor(() -> activity.hasWindowFocus(), "The Android test activity did not gain focus.");
            openPairing(activity);
            waitFor(() -> {
                AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
                return root != null && !root.findAccessibilityNodeInfosByText("Scan QR").isEmpty();
            }, "Pairing dialog did not appear.");
            screenshot("pairing-dialog.png");
            scanPairingQr();
            Thread.sleep(1500);
            screenshot("scanner-private.png");
            try {
                waitFor(() -> {
                    Connection saved = new Connection(getTargetContext()); saved.load();
                    return !saved.token.isEmpty();
                }, "The camera scanner did not save the authenticated connection.");
            } catch (AssertionError e) {
                String status = ((android.widget.TextView)field(activity, "status")).getText().toString();
                Field state = PairQrActivity.class.getDeclaredField("cameraState"); state.setAccessible(true);
                StringBuilder stack = new StringBuilder();
                for (java.util.Map.Entry<Thread, StackTraceElement[]> entry : Thread.getAllStackTraces().entrySet()) {
                    if (!entry.getKey().getName().equals("Maya QR camera")) continue;
                    for (int i = 0; i < Math.min(12, entry.getValue().length); i++) stack.append(" | ").append(entry.getValue()[i]);
                }
                throw new AssertionError(e.getMessage() + " Status: " + status + "; camera: " + state.get(null) + stack);
            }
            screenshot("paired-chat.png");
            Connection restored = new Connection(getTargetContext()); restored.load();
            check(!restored.token.isEmpty(), "Android Keystore restore failed.");
            check(restored.host.equals(details.getString("host")) && restored.port == details.getInt("port") &&
                restored.pin.equalsIgnoreCase(details.getString("fingerprint")), "Scanned endpoint differs from the bridge.");
            openPairing(activity);
            fillPairing(details.getString("host"), details.getString("port"), details.getString("fingerprint"), "incorrect");
            waitFor(() -> "android.widget.TextView".equals(((android.widget.TextView)field(activity, "status")).getClass().getName()) &&
                ((android.widget.TextView)field(activity, "status")).getText().toString().contains("403"),
                "Failed replacement pairing did not report the error.");
            Connection afterFailure = new Connection(getTargetContext()); afterFailure.load();
            check(restored.token.equals(afterFailure.token), "Failed pairing replaced the existing credentials.");
            phase = "chat list";
            check(restored.request(op("list")).getJSONArray("chats").length() > 0, "Chat list failed.");
            phase = "chat history";
            JSONObject history = restored.request(op("history").put("id", "fixture"));
            JSONObject message = history.getJSONArray("messages").getJSONObject(1);
            check(message.getLong("text_size") > 48000, "Long fixture message missing.");
            phase = "first text page";
            JSONObject page = restored.request(op("text_page").put("id", "fixture").put("index", 1)
                .put("text_size", message.getLong("text_size")).put("reasoning_size", message.getLong("reasoning_size"))
                .put("text_offset", 0).put("reasoning_offset", 0));
            long first = page.getLong("text_offset");
            phase = "second text page";
            JSONObject more = restored.request(op("text_page").put("id", "fixture").put("index", 1)
                .put("text_size", message.getLong("text_size")).put("reasoning_size", message.getLong("reasoning_size"))
                .put("text_offset", first).put("reasoning_offset", page.getLong("reasoning_offset"))
                .put("revision", page.getString("revision")));
            check(more.getLong("text_offset") > first, "Text pagination did not advance.");
            byte[] wav = android.util.Base64.decode(audioFixture, android.util.Base64.DEFAULT);
            check(wav.length > 8000 && wav[0] == 'R' && wav[1] == 'I', "Missing synthetic WAV fixture.");
            phase = "transcription";
            JSONObject transcript = restored.request(op("transcribe").put("audio", audioFixture));
            check("Fixture transcription".equals(transcript.optString("text")), "Audio bridge failed.");
            phase = "microphone";
            waitFor(() -> !((String)field(activity, "selected")).isEmpty(), "Chat did not load in the Android UI.");
            // Exercise AudioRecord with the emulator's silent virtual input. Host input stays disabled.
            getUiAutomation().grantRuntimePermission(getTargetContext().getPackageName(), Manifest.permission.RECORD_AUDIO);
            runOnMainSync(() -> {
                try { ((Button)field(activity, "mic")).performClick(); }
                catch (Exception e) { throw new RuntimeException(e); }
            });
            waitFor(() -> ((AtomicBoolean)field(activity, "recording")).get(), "Android microphone did not start.");
            Thread.sleep(1500);
            runOnMainSync(() -> {
                try { ((Button)field(activity, "mic")).performClick(); }
                catch (Exception e) { throw new RuntimeException(e); }
            });
            waitFor(() -> ((EditText)field(activity, "input")).getText().toString().contains("Fixture transcription"),
                "Android microphone did not deliver audio to the transcription bridge.");
            screenshot("voice-draft.png");
            runOnMainSync(() -> {
                try {
                    check(((EditText)field(activity, "input")).getText().toString().equals("Fixture transcription"),
                        "Transcribed draft changed before sending.");
                    check(((Button)field(activity, "send")).isEnabled(), "Send remained disabled after transcription.");
                    ((Button)field(activity, "send")).performClick();
                } catch (Exception e) { throw new RuntimeException(e); }
            });
            waitFor(() -> ((EditText)field(activity, "input")).length() == 0, "Android send did not finish.");
            phase = "sent history";
            check(restored.request(op("history").put("id", "fixture")).getString("proof").equals("sent"), "Send did not reach the bridge.");
            waitFor(() -> {
                ScrollView scroll = (ScrollView)field(activity, "scroll");
                LinearLayout messages = (LinearLayout)field(activity, "messages");
                return messages.getChildCount() >= 4 && messages.getHeight() > scroll.getHeight() &&
                    !scroll.canScrollVertically(1);
            }, "The conversation did not follow the latest sent message.");
            screenshot("voice-sent.png");
            phase = "full message UI";
            runOnMainSync(() -> {
                try {
                    java.lang.reflect.Method method = MainActivity.class.getDeclaredMethod("fullMessage", String.class, int.class, long.class, long.class);
                    method.setAccessible(true); method.invoke(activity, "fixture", 1, message.getLong("text_size"), message.getLong("reasoning_size"));
                } catch (Exception e) { throw new RuntimeException(e); }
            });
            Thread.sleep(2000);
            screenshot("full-message.png");
            waitFor(() -> {
                AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
                if (root == null) return false;
                for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText("Next"))
                    if (node.isEnabled() && node.isClickable()) return node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
                return false;
            }, "Full message navigation did not work.");
            waitFor(() -> {
                AccessibilityNodeInfo root = getUiAutomation().getRootInActiveWindow();
                if (root == null) return false;
                for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText("Close"))
                    if (node.isEnabled() && node.isClickable()) return node.performAction(AccessibilityNodeInfo.ACTION_CLICK);
                return false;
            }, "Full message dialog did not close.");
            waitFor(() -> activity.hasWindowFocus(), "Chat did not regain focus after closing the dialog.");
            phase = "live steering";
            draft(activity, "Start fixture stream"); click(activity, "Send");
            waitFor(() -> (Boolean)field(activity, "chatRunning") && field(activity, "activeStream") != null,
                "The live response did not start.");
            try {
                waitFor(() -> ((android.widget.TextView)field(activity, "liveText")).getText().toString().contains("Fixture streaming response"),
                    "The response did not stream to the chat.");
            } catch (AssertionError e) {
                java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
                new Diagnostics(getTargetContext()).export(out, "device-proof");
                String status = ((android.widget.TextView)field(activity, "status")).getText().toString();
                throw new AssertionError(e.getMessage() + " Status: " + status + " Diagnostics: " + out.toString("UTF-8"));
            }
            draft(activity, "Change course"); click(activity, "/steer");
            waitFor(() -> ((org.json.JSONArray)field(activity, "pendingDirectives")).length() == 1, "Steer did not appear.");
            draft(activity, "Later task"); click(activity, "/queue");
            waitFor(() -> ((org.json.JSONArray)field(activity, "pendingDirectives")).length() == 2, "Queue did not appear.");
            click(activity, "queue · Later task"); editDialog("Edited task");
            waitFor(() -> ((org.json.JSONArray)field(activity, "pendingDirectives")).getJSONObject(1).optString("text").equals("Edited task"),
                "Edited follow-up did not appear.");
            screenshot("live-steering.png");
            click(activity, "■");
            waitFor(() -> !(Boolean)field(activity, "chatRunning"), "Stop did not end the active response.");
            phase = "inline question";
            draft(activity, "Start fixture question"); click(activity, "Send");
            waitFor(() -> ((LinearLayout)field(activity, "questionBox")).getVisibility() == android.view.View.VISIBLE,
                "Agent question did not appear inline.");
            click(activity, "First"); click(activity, "Answer");
            waitFor(() -> ((LinearLayout)field(activity, "questionBox")).getVisibility() == android.view.View.GONE,
                "Inline question was not answered.");
            phase = "interrupt and send";
            draft(activity, "Follow-up now"); click(activity, "Interrupt & send");
            waitFor(() -> ((EditText)field(activity, "input")).length() == 0 && (Boolean)field(activity, "chatRunning"),
                "Interrupt and send did not start the follow-up.");
            click(activity, "■");
            waitFor(() -> !(Boolean)field(activity, "chatRunning"), "The follow-up did not stop.");
            runOnMainSync(activity::finish);
            // Android may display a crash dialog. Run this after all UI checks.
            phase = "crash diagnostics";
            getTargetContext().startService(new Intent(getTargetContext(), CrashProofService.class));
            waitFor(() -> {
                java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
                new Diagnostics(getTargetContext()).export(out, "device-proof");
                String report = new String(out.toByteArray(), StandardCharsets.UTF_8);
                check(!report.contains("private-crash-marker"), "Crash message leaked into diagnostics.");
                return report.contains("\"operation\":\"process\"") && report.contains("\"outcome\":\"uncaught\"") &&
                    report.contains("IllegalStateException");
            }, "Uncaught process crash was not recorded.");
            result.putString("proof", "PASS: Android QR pairing, Keystore, pinned TLS, streaming, steer, queue edit, stop, inline question, interrupt and send, text pages, AudioRecord, Whisper bridge, crash diagnostics");
            finish(Activity.RESULT_OK, result);
        } catch (Throwable e) {
            result.putString("proof", "FAIL at " + phase + ": " + e.getClass().getSimpleName() + ": " + e.getMessage());
            finish(Activity.RESULT_CANCELED, result);
        }
    }
}
