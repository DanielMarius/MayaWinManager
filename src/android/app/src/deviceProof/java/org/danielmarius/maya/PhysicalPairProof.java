package org.danielmarius.maya;

import android.app.Activity;
import android.app.Instrumentation;
import android.os.Bundle;
import android.util.Base64;
import org.json.JSONObject;
import java.io.BufferedReader;
import java.io.File;
import java.io.InputStreamReader;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.KeyStore;
import javax.net.ssl.SSLHandshakeException;

// Test-only, headless. Pairing details arrive over the existing SSH/USB connection.
public final class PhysicalPairProof extends Instrumentation {
    private String host;
    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        host = args.getString("host", "");
        start();
    }
    private static void check(boolean ok, String message) { if (!ok) throw new AssertionError(message); }
    private static JSONObject op(String name) throws Exception { return new JSONObject().put("op", name); }
    @Override public void onStart() {
        Bundle result = new Bundle();
        try {
            JSONObject details;
            try (ServerSocket server = new ServerSocket(28765, 1, InetAddress.getByName("127.0.0.1"))) {
                server.setSoTimeout(60000);
                try (Socket client = server.accept()) {
                    client.setSoTimeout(10000);
                    details = new JSONObject(new BufferedReader(new InputStreamReader(client.getInputStream(), StandardCharsets.UTF_8)).readLine());
                }
            }
            Connection connection = new Connection(getTargetContext());
            connection.endpoint(host, details.getInt("port"), details.getString("fingerprint"));
            connection.token = connection.request(op("pair").put("code", details.getString("code"))).getString("token");
            connection.save();
            check(getTargetContext().getSharedPreferences("pairing", 0).edit().commit(), "Preferences did not persist.");
            Connection restored = new Connection(getTargetContext()); restored.load();
            check(!restored.token.isEmpty() && restored.token.equals(connection.token), "Keystore restore failed.");
            KeyStore keys = KeyStore.getInstance("AndroidKeyStore"); keys.load(null);
            check(keys.containsAlias("maya.mobile.pairing"), "Android Keystore key missing.");
            File prefs = new File(getTargetContext().getApplicationInfo().dataDir, "shared_prefs/pairing.xml");
            String stored = new String(Files.readAllBytes(prefs.toPath()), StandardCharsets.UTF_8);
            check(!stored.contains(connection.token), "Bearer token stored in plaintext.");
            String wrongPin = (restored.pin.charAt(0) == '0' ? "1" : "0") + restored.pin.substring(1);
            boolean rejected = false;
            try { PinnedHttps.request(host, restored.port, wrongPin, restored.token, op("list").toString(), 5000); }
            catch (SSLHandshakeException expected) { rejected = true; }
            check(rejected, "Incorrect certificate pin was accepted.");
            rejected = false;
            try { PinnedHttps.request(host, restored.port, restored.pin, "", op("list").toString(), 5000); }
            catch (Exception expected) { rejected = expected.getMessage().contains("HTTP 401"); }
            check(rejected, "Unauthenticated request was accepted.");
            check(restored.request(op("list")).getJSONArray("chats").length() > 0, "Chat list failed.");
            JSONObject message = restored.request(op("history").put("id", "fixture")).getJSONArray("messages").getJSONObject(1);
            JSONObject page = restored.request(op("text_page").put("id", "fixture").put("index", 1)
                .put("text_size", message.getLong("text_size")).put("reasoning_size", message.getLong("reasoning_size"))
                .put("text_offset", 0).put("reasoning_offset", 0));
            check(page.getLong("text_offset") > 0, "Text page failed.");
            check(restored.request(op("send").put("text", "Device proof message")).optBoolean("ok"), "Send failed.");
            String wav = Base64.encodeToString(MainActivity.wav(new byte[16000]), Base64.NO_WRAP);
            check("Fixture transcription".equals(restored.request(op("transcribe").put("audio", wav)).optString("text")), "Audio bridge failed.");
            result.putString("proof", "PASS: physical Android Keystore, pinned TLS, authorization, chat pages, send, audio bridge");
            finish(Activity.RESULT_OK, result);
        } catch (Throwable e) {
            result.putString("proof", "FAIL: " + e.getClass().getSimpleName());
            finish(Activity.RESULT_CANCELED, result);
        }
    }
}
