package org.danielmarius.maya;

import java.net.URI;
import java.util.HashMap;
import java.util.Map;

// QR fields are deliberately ASCII and bounded. No redirects or URLs are followed.
final class PairingQr {
    final String host, pin, code;
    final int port;
    private PairingQr(String host, int port, String pin, String code) {
        this.host = host; this.port = port; this.pin = pin; this.code = code;
    }
    static PairingQr parse(String value) {
        try {
            if (value == null || value.length() > 256) throw new IllegalArgumentException();
            URI u = new URI(value);
            if (!"maya-mobile".equals(u.getScheme()) || !"pair".equals(u.getRawAuthority()) ||
                u.getRawFragment() != null || (u.getRawPath() != null && !u.getRawPath().isEmpty()))
                throw new IllegalArgumentException();
            Map<String,String> fields = new HashMap<>();
            for (String part : u.getRawQuery().split("&", -1)) {
                String[] kv = part.split("=", -1);
                if (kv.length != 2 || fields.put(kv[0],kv[1]) != null) throw new IllegalArgumentException();
            }
            if (fields.size() != 4) throw new IllegalArgumentException();
            String host=fields.get("host"), pin=fields.get("pin"), code=fields.get("code"), port=fields.get("port");
            if (host == null || pin == null || code == null || port == null || !pin.matches("(?i)[0-9a-f]{64}") ||
                !code.matches("(?i)[0-9a-f]{32}") || !port.matches("[0-9]{1,5}")) throw new IllegalArgumentException();
            Endpoint validator = new Endpoint(host,Integer.parseInt(port),pin);
            return new PairingQr(validator.host,validator.port,validator.pin,code);
        } catch (Exception e) { throw new IllegalArgumentException("Invalid Maya pairing QR.",e); }
    }
}
