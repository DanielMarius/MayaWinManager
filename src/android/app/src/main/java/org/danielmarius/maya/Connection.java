package org.danielmarius.maya;

import android.content.Context;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;
import org.json.JSONObject;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

final class Connection {
    private static final String ALIAS = "maya.mobile.pairing";
    private final Context context;
    private final Diagnostics diagnostics;
    volatile String host = "", pin = "", token = "";
    volatile int port;
    Connection(Context context) {
        this.context = context == null ? null : context.getApplicationContext();
        diagnostics = context == null ? null : new Diagnostics(context);
    }
    private SecretKey key() throws Exception {
        KeyStore store = KeyStore.getInstance("AndroidKeyStore");
        store.load(null);
        if (store.containsAlias(ALIAS)) return (SecretKey) store.getKey(ALIAS, null);
        KeyGenerator gen = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore");
        gen.init(new KeyGenParameterSpec.Builder(ALIAS, KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
            .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE).build());
        return gen.generateKey();
    }
    void save() throws Exception {
        JSONObject obj = new JSONObject().put("host", host).put("port", port).put("pin", pin).put("token", token);
        Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
        cipher.init(Cipher.ENCRYPT_MODE, key());
        byte[] encrypted = cipher.doFinal(obj.toString().getBytes(StandardCharsets.UTF_8));
        if (!context.getSharedPreferences("pairing", 0).edit().putString("iv", Base64.encodeToString(cipher.getIV(), Base64.NO_WRAP))
            .putString("data", Base64.encodeToString(encrypted, Base64.NO_WRAP)).commit())
            throw new java.io.IOException("Could not save pairing on this device.");
    }
    void load() {
        try {
            android.content.SharedPreferences prefs = context.getSharedPreferences("pairing", 0);
            if (!prefs.contains("data")) return;
            Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
            cipher.init(Cipher.DECRYPT_MODE, key(), new GCMParameterSpec(128, Base64.decode(prefs.getString("iv", ""), Base64.NO_WRAP)));
            JSONObject o = new JSONObject(new String(cipher.doFinal(Base64.decode(prefs.getString("data", ""), Base64.NO_WRAP)), StandardCharsets.UTF_8));
            host = o.getString("host"); port = o.getInt("port"); pin = o.getString("pin"); token = o.getString("token");
        } catch (Exception ignored) { host = pin = token = ""; port = 0; }
    }
    void forget() {
        context.getSharedPreferences("pairing", 0).edit().clear().apply();
        host = pin = token = ""; port = 0;
    }
    void endpoint(String h, int p, String fingerprint) {
        Endpoint endpoint = new Endpoint(h, p, fingerprint);
        host = endpoint.host; port = endpoint.port; pin = endpoint.pin;
    }
    JSONObject request(JSONObject payload) throws Exception {
        return request(payload, 200000);
    }
    JSONObject request(JSONObject payload, int readTimeout) throws Exception {
        String op = payload.optString("op", "unknown");
        long start = android.os.SystemClock.elapsedRealtime();
        try {
            JSONObject reply = new JSONObject(PinnedHttps.request(host, port, pin, token, payload.toString(), readTimeout));
            if (reply.has("error") && diagnostics != null)
                diagnostics.event(op, "server_error", android.os.SystemClock.elapsedRealtime() - start, null);
            return reply;
        } catch (Exception e) {
            if (diagnostics != null) diagnostics.event(op, "failed", android.os.SystemClock.elapsedRealtime() - start,
                e instanceof PinnedHttps.HttpFailure ? ((PinnedHttps.HttpFailure)e).status : -1, -1, e);
            throw e;
        }
    }
}
