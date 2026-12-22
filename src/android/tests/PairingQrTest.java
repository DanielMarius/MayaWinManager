package org.danielmarius.maya;

import com.google.zxing.BinaryBitmap;
import com.google.zxing.MultiFormatReader;
import com.google.zxing.RGBLuminanceSource;
import com.google.zxing.common.HybridBinarizer;
import java.awt.image.BufferedImage;
import java.nio.file.Files;
import java.nio.file.Paths;
import javax.imageio.ImageIO;

public final class PairingQrTest {
    private static void reject(String value) {
        try { PairingQr.parse(value); throw new AssertionError("Invalid QR accepted"); }
        catch (IllegalArgumentException expected) {}
    }
    public static void main(String[] args) throws Exception {
        BufferedImage image = ImageIO.read(Paths.get(args[0]).toFile());
        int w = image.getWidth(), h = image.getHeight();
        int[] pixels = image.getRGB(0, 0, w, h, null, 0, w);
        String decoded = new MultiFormatReader().decode(new BinaryBitmap(
            new HybridBinarizer(new RGBLuminanceSource(w, h, pixels)))).getText();
        if (!decoded.equals(Files.readString(Paths.get(args[1])))) throw new AssertionError("QR mismatch");
        PairingQr qr = PairingQr.parse(decoded);
        if (!qr.host.equals("192.168.1.20") || qr.port != 43210 ||
            qr.pin.length() != 64 || qr.code.length() != 32) throw new AssertionError("Invalid fields");
        reject(decoded + "&code=bad"); reject(decoded.replace("192.168.1.20", "256.1.2.3"));
        reject(decoded.replace("43210", "65536")); reject(decoded + "#fragment");
        reject(decoded.replace("192.168.1.20", "127.0.0.1"));
        reject(decoded.replace("192.168.1.20", "8.8.8.8"));
        reject(decoded.replace("192.168.1.20", "172.32.0.1"));
        reject(decoded.replace("maya-mobile://pair", "https://pair"));
        reject("maya-mobile://pair"); reject(null);
        System.out.println("Native QR to Android decoder, endpoint and rejection checks passed.");
    }
}
