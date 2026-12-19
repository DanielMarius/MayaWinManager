package org.danielmarius.maya;

import android.content.Context;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.security.cert.X509Certificate;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLContext;
import javax.net.ssl.TrustManager;
import javax.net.ssl.X509TrustManager;

final class Connection {
    private static final String ALIAS = "maya.mobile.pairing";
    private final Context context;
    volatile String host = "", pin = "", token = "";
    volatile int port;
    Connection(Context context) { this.context = context.getApplicationContext(); }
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
        context.getSharedPreferences("pairing", 0).edit().putString("iv", Base64.encodeToString(cipher.getIV(), Base64.NO_WRAP))
            .putString("data", Base64.encodeToString(encrypted, Base64.NO_WRAP)).apply();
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
        String[] parts = h.split("\\.", -1);
        boolean valid = parts.length == 4;
        if (valid) for (String part : parts) {
            if (!part.matches("0|[1-9][0-9]{0,2}") || Integer.parseInt(part) > 255) { valid = false; break; }
        }
        if (!valid || p < 1 || p > 65535 || !fingerprint.matches("(?i)[0-9a-f]{64}"))
            throw new IllegalArgumentException("Enter a LAN IPv4 address, port and 64 hexadecimal fingerprint characters.");
        host = h; port = p; pin = fingerprint.toUpperCase(java.util.Locale.US);
    }
    JSONObject request(JSONObject payload) throws Exception {
        return request(payload, 200000);
    }
    JSONObject request(JSONObject payload, int readTimeout) throws Exception {
        final String expected = pin;
        if (expected.length() != 64) throw new Exception("Pairing details are missing.");
        X509TrustManager trust = new X509TrustManager() {
            public X509Certificate[] getAcceptedIssuers() { return new X509Certificate[0]; }
            public void checkClientTrusted(X509Certificate[] c, String a) throws java.security.cert.CertificateException {
                throw new java.security.cert.CertificateException("Client certificates are unsupported.");
            }
            public void checkServerTrusted(X509Certificate[] c, String a) throws java.security.cert.CertificateException {
                try {
                    if (c == null || c.length != 1) throw new Exception("Unexpected certificate chain.");
                    c[0].checkValidity(); c[0].verify(c[0].getPublicKey());
                    byte[] digest = MessageDigest.getInstance("SHA-256").digest(c[0].getEncoded());
                    StringBuilder hex = new StringBuilder();
                    for (byte b : digest) hex.append(String.format(java.util.Locale.US, "%02X", b & 255));
                    if (!MessageDigest.isEqual(hex.toString().getBytes(StandardCharsets.US_ASCII),
                            expected.getBytes(StandardCharsets.US_ASCII))) throw new Exception("Certificate fingerprint changed.");
                } catch (Exception e) { throw new java.security.cert.CertificateException(e); }
            }
        };
        SSLContext ssl = SSLContext.getInstance("TLSv1.2");
        ssl.init(null, new TrustManager[]{trust}, new SecureRandom());
        HttpsURLConnection c = (HttpsURLConnection) new URL("https://" + host + ":" + port + "/api").openConnection();
        c.setSSLSocketFactory(ssl.getSocketFactory());
        // The user verified the exact certificate fingerprint above.
        c.setHostnameVerifier((hostname, session) -> hostname.equals(host));
        c.setInstanceFollowRedirects(false); c.setConnectTimeout(5000); c.setReadTimeout(readTimeout);
        c.setRequestMethod("POST"); c.setDoOutput(true); c.setRequestProperty("Content-Type", "application/json");
        if (!token.isEmpty()) c.setRequestProperty("Authorization", "Bearer " + token);
        byte[] bytes = payload.toString().getBytes(StandardCharsets.UTF_8);
        c.setFixedLengthStreamingMode(bytes.length);
        try {
            try (java.io.OutputStream out = c.getOutputStream()) { out.write(bytes); }
            int status = c.getResponseCode();
            if (status != 200) throw new Exception("Bridge returned HTTP " + status + ". Check pairing and the Manager.");
            try (InputStream in = c.getInputStream(); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
                byte[] buf = new byte[8192]; int n;
                while ((n = in.read(buf)) != -1) {
                    if (out.size() + n > 1024 * 1024) throw new Exception("Response exceeds the size limit.");
                    out.write(buf, 0, n);
                }
                return new JSONObject(new String(out.toByteArray(), StandardCharsets.UTF_8));
            }
        } finally { c.disconnect(); }
    }
}
