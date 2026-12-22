package org.danielmarius.maya;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import javax.net.ssl.SSLHandshakeException;

public final class PinnedHttpsTest {
    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    public static void main(String[] args) throws Exception {
        // The temporary pairing token travels over stdin, never through command-line arguments.
        BufferedReader input = new BufferedReader(new InputStreamReader(System.in, StandardCharsets.UTF_8));
        String host = input.readLine();
        int port = Integer.parseInt(input.readLine());
        String pin = input.readLine(), token = input.readLine();
        String wrong = (pin.charAt(0) == '0' ? "1" : "0") + pin.substring(1);
        boolean rejected = false;
        try { PinnedHttps.request(host, port, wrong, "", "{\"op\":\"list\"}", 10000); }
        catch (SSLHandshakeException expected) { rejected = true; }
        check(rejected, "An incorrect certificate pin was accepted.");
        rejected = false;
        try { PinnedHttps.request(host, port, pin, "", "{\"op\":\"list\"}", 10000); }
        catch (Exception expected) { rejected = expected.getMessage().contains("HTTP 401"); }
        check(rejected, "An unauthenticated request was accepted.");
        String response = PinnedHttps.request(host, port, pin, token, "{\"op\":\"list\"}", 10000);
        check(response.contains("\"ok\":true"), "The authenticated request did not reach the bridge.");
        for (int size : new int[]{48000, 48000, 48000}) {
            String large = PinnedHttps.request(host, port, pin, token, "{\"op\":\"history\",\"large\":true}", 10000);
            check(large.contains("\"text\":\"" + repeat('x', size) + "\""), "Multi-record TLS response was corrupted.");
        }
        System.out.println("Android client TLS pinning and authenticated bridge requests passed.");
    }
    private static String repeat(char value, int count) {
        char[] text = new char[count]; java.util.Arrays.fill(text, value); return new String(text);
    }
}
