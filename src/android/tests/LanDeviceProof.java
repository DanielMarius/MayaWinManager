package org.danielmarius.maya;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import javax.net.ssl.SSLHandshakeException;
import org.json.JSONObject;

// Headless test launched with app_process. It never opens or changes an installed app.
public final class LanDeviceProof {
    private static void check(boolean ok, String message) {
        if (!ok) throw new AssertionError(message);
    }

    private static void rejectedAddress(String host, String pin) {
        try { new Endpoint(host, 8765, pin); }
        catch (IllegalArgumentException expected) { return; }
        throw new AssertionError("A non-LAN address was accepted.");
    }

    public static void main(String[] args) {
        try {
            BufferedReader input = new BufferedReader(new InputStreamReader(System.in, StandardCharsets.UTF_8));
            PairingQr qr = PairingQr.parse(input.readLine());
            rejectedAddress("127.0.0.1", qr.pin);
            rejectedAddress("8.8.8.8", qr.pin);
            String wrong = (qr.pin.charAt(0) == '0' ? "1" : "0") + qr.pin.substring(1);
            boolean rejected = false;
            try { PinnedHttps.request(qr.host, qr.port, wrong, "", "{\"op\":\"list\"}", 5000); }
            catch (SSLHandshakeException expected) { rejected = true; }
            check(rejected, "Incorrect TLS pin accepted.");
            rejected = false;
            try { PinnedHttps.request(qr.host, qr.port, qr.pin, "", "{\"op\":\"list\"}", 5000); }
            catch (Exception expected) { rejected = expected.getMessage().contains("HTTP 401"); }
            check(rejected, "Unauthenticated request accepted.");
            JSONObject reply = new JSONObject(PinnedHttps.request(qr.host, qr.port, qr.pin, "",
                new JSONObject().put("op", "pair").put("code", qr.code).toString(), 5000));
            String token = reply.getString("token");
            check(token.length() == 64, "Invalid API key.");
            rejected = false;
            try {
                PinnedHttps.request(qr.host, qr.port, qr.pin, "",
                    new JSONObject().put("op", "pair").put("code", qr.code).toString(), 5000);
            } catch (Exception expected) { rejected = expected.getMessage().contains("HTTP 403"); }
            check(rejected, "Pairing code was reusable.");
            JSONObject list = new JSONObject(PinnedHttps.request(qr.host, qr.port, qr.pin, token,
                "{\"op\":\"list\"}", 5000));
            check(list.getJSONArray("chats").getJSONObject(0).getString("id").equals("fixture"),
                "Authenticated request did not reach the isolated fixture.");
            System.out.println("PASS: physical Android private-LAN TLS, QR payload, pin, one-time pairing and authentication.");
        } catch (Throwable failure) {
            System.out.println("FAIL: " + failure.getClass().getSimpleName());
            System.exit(1);
        }
        System.exit(0);
    }
}
