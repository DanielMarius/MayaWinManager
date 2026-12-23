package org.danielmarius.maya;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.InputStreamReader;
import java.io.BufferedReader;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.security.cert.CertificateException;
import java.security.cert.X509Certificate;
import java.util.Locale;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLContext;
import javax.net.ssl.TrustManager;
import javax.net.ssl.X509TrustManager;

// Shared by the Android client and the isolated bridge integration test.
final class PinnedHttps {
    private PinnedHttps() {}

    static final class HttpFailure extends java.io.IOException {
        final int status;
        HttpFailure(int status) {
            super("Bridge returned HTTP " + status + ". Check pairing and the Manager.");
            this.status = status;
        }
    }

    private static HttpsURLConnection open(String host, int port, String pin, String token, String payload, int readTimeout) throws Exception {
        if (pin == null || !pin.matches("[0-9A-F]{64}")) throw new Exception("Pairing details are missing.");
        new Endpoint(host, port, pin); // Reject public addresses even for previously saved pairings.
        final String expected = pin;
        X509TrustManager trust = new X509TrustManager() {
            public X509Certificate[] getAcceptedIssuers() { return new X509Certificate[0]; }
            public void checkClientTrusted(X509Certificate[] chain, String auth) throws CertificateException {
                throw new CertificateException("Client certificates are unsupported.");
            }
            public void checkServerTrusted(X509Certificate[] chain, String auth) throws CertificateException {
                try {
                    if (chain == null || chain.length != 1) throw new Exception("Unexpected certificate chain.");
                    chain[0].checkValidity();
                    chain[0].verify(chain[0].getPublicKey());
                    byte[] digest = MessageDigest.getInstance("SHA-256").digest(chain[0].getEncoded());
                    StringBuilder hex = new StringBuilder();
                    for (byte b : digest) hex.append(String.format(Locale.US, "%02X", b & 255));
                    if (!MessageDigest.isEqual(hex.toString().getBytes(StandardCharsets.US_ASCII),
                            expected.getBytes(StandardCharsets.US_ASCII))) throw new Exception("Certificate fingerprint changed.");
                } catch (Exception e) { throw new CertificateException(e); }
            }
        };
        SSLContext ssl = SSLContext.getInstance("TLSv1.2");
        ssl.init(null, new TrustManager[]{trust}, new SecureRandom());
        HttpsURLConnection connection = (HttpsURLConnection) new URL("https://" + host + ":" + port + "/api").openConnection();
        connection.setSSLSocketFactory(ssl.getSocketFactory());
        // The user verified the exact certificate fingerprint above.
        connection.setHostnameVerifier((hostname, session) -> hostname.equals(host));
        connection.setInstanceFollowRedirects(false);
        connection.setConnectTimeout(5000);
        connection.setReadTimeout(readTimeout);
        connection.setRequestMethod("POST");
        connection.setDoOutput(true);
        connection.setRequestProperty("Content-Type", "application/json");
        connection.setRequestProperty("Connection", "close");
        if (token != null && !token.isEmpty()) connection.setRequestProperty("Authorization", "Bearer " + token);
        byte[] bytes = payload.getBytes(StandardCharsets.UTF_8);
        connection.setFixedLengthStreamingMode(bytes.length);
        try {
            try (OutputStream out = connection.getOutputStream()) { out.write(bytes); }
            int status = connection.getResponseCode();
            if (status != 200) throw new HttpFailure(status);
            return connection;
        } catch (Exception e) { connection.disconnect(); throw e; }
    }

    static String request(String host, int port, String pin, String token, String payload, int readTimeout) throws Exception {
        HttpsURLConnection connection = open(host, port, pin, token, payload, readTimeout);
        try {
            try (InputStream in = connection.getInputStream(); ByteArrayOutputStream out = new ByteArrayOutputStream()) {
                byte[] buffer = new byte[8192];
                int count;
                while ((count = in.read(buffer)) != -1) {
                    if (out.size() + count > 1024 * 1024) throw new Exception("Response exceeds the size limit.");
                    out.write(buffer, 0, count);
                }
                return new String(out.toByteArray(), StandardCharsets.UTF_8);
            }
        } finally { connection.disconnect(); }
    }

    interface FrameReceiver { boolean frame(String frame) throws Exception; }

    static final class TurnStream {
        private volatile boolean closed;
        private volatile HttpsURLConnection connection;
        volatile int httpStatus = -1;
        void close() {
            closed = true;
            HttpsURLConnection current = connection;
            if (current != null) current.disconnect();
        }
        boolean read(String host, int port, String pin, String token, String payload, FrameReceiver receiver) throws Exception {
            HttpsURLConnection current = open(host, port, pin, token, payload, 15000);
            httpStatus = 200;
            connection = current;
            try {
                if (closed) return false;
                try (BufferedReader in = new BufferedReader(new InputStreamReader(current.getInputStream(), StandardCharsets.UTF_8))) {
                    StringBuilder line = new StringBuilder();
                    int c; boolean done = false;
                    while (!closed && (c = in.read()) != -1) {
                        if (c == '\n') {
                            if (line.length() != 0) {
                                if (receiver.frame(line.toString())) { done = true; break; }
                            }
                            line.setLength(0);
                        } else {
                            if (line.length() >= 65536) throw new Exception("Stream frame exceeds the size limit.");
                            line.append((char)c);
                        }
                    }
                    if (!closed && !done) throw new java.io.EOFException("Stream ended before completion.");
                    return done;
                }
            } finally { connection = null; current.disconnect(); }
        }
    }
}
