package org.danielmarius.maya;

import java.util.Locale;

// Shared by manual pairing and QR parsing.
final class Endpoint {
    final String host, pin;
    final int port;
    Endpoint(String host, int port, String pin) {
        String[] parts = host == null ? new String[0] : host.split("\\.", -1);
        boolean valid = parts.length == 4;
        if (valid) for (String part : parts) {
            if (!part.matches("0|[1-9][0-9]{0,2}") || Integer.parseInt(part) > 255) {
                valid = false; break;
            }
        }
        if (!valid || port < 1 || port > 65535 || pin == null || !pin.matches("(?i)[0-9a-f]{64}"))
            throw new IllegalArgumentException("Enter a LAN IPv4 address, port and 64 hexadecimal fingerprint characters.");
        this.host = host; this.port = port; this.pin = pin.toUpperCase(Locale.US);
    }
}
