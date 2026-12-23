package org.danielmarius.maya;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ImageFormat;
import android.graphics.Paint;
import android.graphics.RectF;
import android.hardware.camera2.CameraCaptureSession;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraDevice;
import android.hardware.camera2.CameraManager;
import android.media.Image;
import android.media.ImageReader;
import android.os.Bundle;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Log;
import android.util.Size;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.widget.Toast;
import com.google.zxing.BinaryBitmap;
import com.google.zxing.BarcodeFormat;
import com.google.zxing.DecodeHintType;
import com.google.zxing.MultiFormatReader;
import com.google.zxing.PlanarYUVLuminanceSource;
import com.google.zxing.common.HybridBinarizer;
import java.nio.ByteBuffer;
import java.util.Collections;
import java.util.EnumMap;

public final class PairQrActivity extends Activity {
    private static final String TAG = "MayaQrCamera";
    private static volatile String cameraState = "created"; // Never contains QR contents.
    private HandlerThread thread;
    private Handler handler;
    private CameraDevice camera;
    private CameraCaptureSession session;
    private ImageReader images;
    private Preview preview;
    private final MultiFormatReader reader = new MultiFormatReader();
    private Diagnostics diagnostics;
    private volatile int generation;
    private boolean resumed, done, invalidCodeSeen;
    private int rotation, frames;
    private long lastFrame;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        diagnostics = new Diagnostics(this);
        thread = new HandlerThread("Maya QR camera");
        thread.start(); handler = new Handler(thread.getLooper());
        EnumMap<DecodeHintType, Object> hints = new EnumMap<>(DecodeHintType.class);
        hints.put(DecodeHintType.POSSIBLE_FORMATS, Collections.singletonList(BarcodeFormat.QR_CODE));
        reader.setHints(hints);
        FrameLayout root = new FrameLayout(this);
        preview = new Preview(); root.addView(preview, new FrameLayout.LayoutParams(-1, -1));
        root.addView(new ScanGuide(), new FrameLayout.LayoutParams(-1, -1));
        TextView hint = new TextView(this); hint.setText("Scan Maya pairing code");
        hint.setTextSize(20); hint.setGravity(Gravity.CENTER); hint.setTextColor(Color.WHITE);
        hint.setBackgroundColor(0xcc101320); hint.setPadding(16, 16, 16, 16);
        root.addView(hint, new FrameLayout.LayoutParams(-1, -2, Gravity.BOTTOM));
        setContentView(root);
    }

    private final class ScanGuide extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        ScanGuide() { super(PairQrActivity.this); setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO); }
        @Override protected void onDraw(Canvas c) {
            float density = getResources().getDisplayMetrics().density;
            float size = Math.min(getWidth() * .76f, getHeight() * .57f);
            float l = (getWidth()-size)/2, t = (getHeight()-size)/2, r = l+size, b = t+size;
            p.setColor(0x880b1020); p.setStyle(Paint.Style.FILL);
            c.drawRect(0,0,getWidth(),t,p); c.drawRect(0,b,getWidth(),getHeight(),p);
            c.drawRect(0,t,l,b,p); c.drawRect(r,t,getWidth(),b,p);
            p.setColor(0xff75baff); p.setStrokeWidth(3*density); p.setStyle(Paint.Style.STROKE);
            float corner = 24*density;
            for (float x : new float[]{l,r}) for (float y : new float[]{t,b}) {
                float dx = x == l ? corner : -corner, dy = y == t ? corner : -corner;
                c.drawLine(x,y,x+dx,y,p); c.drawLine(x,y,x,y+dy,p);
            }
        }
    }

    private final class Preview extends View {
        private Bitmap bitmap;
        private int angle;
        private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        Preview() { super(PairQrActivity.this); setBackgroundColor(Color.BLACK); }
        void show(Bitmap value, int degrees) { bitmap = value; angle = degrees; invalidate(); }
        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            if (bitmap == null) return;
            canvas.save();
            canvas.translate(getWidth() / 2f, getHeight() / 2f);
            canvas.rotate(angle);
            boolean sideways = angle % 180 != 0;
            float w = sideways ? getHeight() : getWidth(), h = sideways ? getWidth() : getHeight();
            float scale = Math.max(w / bitmap.getWidth(), h / bitmap.getHeight());
            float x = bitmap.getWidth() * scale / 2, y = bitmap.getHeight() * scale / 2;
            canvas.drawBitmap(bitmap, null, new RectF(-x, -y, x, y), paint);
            canvas.restore();
        }
    }

    @Override protected void onResume() {
        super.onResume(); resumed = true;
        if (checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[]{Manifest.permission.CAMERA}, 21);
        else startCamera();
    }
    @Override public void onRequestPermissionsResult(int code, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(code, permissions, results);
        if (code == 21) {
            if (results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED) {
                if (resumed) startCamera();
            } else { diagnostics.event("qr_camera", "permission_denied", 0, null); finish(); }
        }
    }
    @Override protected void onPause() {
        resumed = false; generation++;
        handler.post(this::closeCamera);
        super.onPause();
    }
    @Override protected void onDestroy() {
        generation++;
        handler.post(() -> { closeCamera(); thread.quitSafely(); });
        super.onDestroy();
    }
    private void closeCamera() {
        if (session != null) { session.close(); session = null; }
        if (camera != null) { camera.close(); camera = null; }
        if (images != null) { images.close(); images = null; }
    }
    private void fail(int request, String reason) {
        if (request != generation) return;
        cameraState = reason; Log.w(TAG, reason);
        diagnostics.event("qr_camera", reason, 0, null);
        closeCamera();
        runOnUiThread(() -> {
            if (request != generation || !resumed || done) return;
            Toast.makeText(this, "Could not open the camera. Use manual pairing or try again.", Toast.LENGTH_LONG).show();
            finish();
        });
    }
    private void startCamera() {
        final int request = ++generation;
        final int displayRotation = getWindowManager().getDefaultDisplay().getRotation() * 90;
        handler.post(() -> {
            if (request != generation) return;
            closeCamera(); frames = 0; lastFrame = 0;
            try {
                CameraManager manager = (CameraManager)getSystemService(CAMERA_SERVICE);
                String chosen = null;
                for (String id : manager.getCameraIdList()) {
                    CameraCharacteristics info = manager.getCameraCharacteristics(id);
                    if (chosen == null) chosen = id;
                    if (Integer.valueOf(CameraCharacteristics.LENS_FACING_BACK).equals(info.get(CameraCharacteristics.LENS_FACING))) {
                        chosen = id; break;
                    }
                }
                if (chosen == null) { fail(request, "no camera"); return; }
                CameraCharacteristics info = manager.getCameraCharacteristics(chosen);
                android.hardware.camera2.params.StreamConfigurationMap map =
                    info.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
                Size[] sizes = map == null ? null : map.getOutputSizes(ImageFormat.YUV_420_888);
                if (sizes == null || sizes.length == 0) { fail(request, "no YUV camera"); return; }
                Size size = null;
                for (Size s : sizes) {
                    if (s.getWidth() <= 1280 && s.getHeight() <= 1280 &&
                        (size == null || (long)s.getWidth() * s.getHeight() > (long)size.getWidth() * size.getHeight())) size = s;
                }
                if (size == null) size = sizes[0];
                Integer sensor = info.get(CameraCharacteristics.SENSOR_ORIENTATION);
                boolean front = Integer.valueOf(CameraCharacteristics.LENS_FACING_FRONT).equals(info.get(CameraCharacteristics.LENS_FACING));
                rotation = ((sensor == null ? 0 : sensor) + (front ? displayRotation : -displayRotation) + 360) % 360;
                images = ImageReader.newInstance(size.getWidth(), size.getHeight(), ImageFormat.YUV_420_888, 2);
                images.setOnImageAvailableListener(source -> frame(source, request), handler);
                cameraState = "opening camera";
                manager.openCamera(chosen, new CameraDevice.StateCallback() {
                    @Override public void onOpened(CameraDevice device) {
                        if (request != generation) { device.close(); return; }
                        camera = device; cameraState = "camera opened";
                        try {
                            cameraState = "getting output";
                            android.view.Surface output = images.getSurface();
                            cameraState = "creating session";
                            device.createCaptureSession(Collections.singletonList(output), new CameraCaptureSession.StateCallback() {
                                @Override public void onConfigured(CameraCaptureSession capture) {
                                    if (request != generation) { capture.close(); return; }
                                    cameraState = "session configured";
                                    session = capture;
                                    try {
                                        android.hardware.camera2.CaptureRequest.Builder builder = device.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
                                        builder.addTarget(output);
                                        builder.set(android.hardware.camera2.CaptureRequest.CONTROL_MODE, android.hardware.camera2.CaptureRequest.CONTROL_MODE_AUTO);
                                        capture.setRepeatingRequest(builder.build(), null, handler);
                                        cameraState = "preview started"; Log.i(TAG, "Preview started");
                                    } catch (Exception e) { fail(request, "preview failed " + e.getClass().getSimpleName()); }
                                }
                                @Override public void onConfigureFailed(CameraCaptureSession capture) {
                                    capture.close(); fail(request, "camera configuration failed");
                                }
                            }, handler);
                            cameraState = "waiting for session";
                        } catch (Exception e) { fail(request, "session failed " + e.getClass().getSimpleName()); }
                    }
                    @Override public void onDisconnected(CameraDevice device) { device.close(); fail(request, "camera disconnected"); }
                    @Override public void onError(CameraDevice device, int error) { device.close(); fail(request, "camera error " + error); }
                }, handler);
            } catch (Exception e) { fail(request, "camera failed " + e.getClass().getSimpleName()); }
        });
    }
    private void frame(ImageReader source, int request) {
        try (Image image = source.acquireLatestImage()) {
            if (image == null || request != generation) return;
            if (frames++ == 0) { cameraState = "receiving frames"; Log.i(TAG, "First frame"); }
            long now = android.os.SystemClock.elapsedRealtime();
            if (now - lastFrame < 180) return;
            lastFrame = now;
            int width = image.getWidth(), height = image.getHeight();
            Image.Plane plane = image.getPlanes()[0];
            ByteBuffer buffer = plane.getBuffer();
            int base = buffer.position(), row = plane.getRowStride(), pixel = plane.getPixelStride();
            byte[] luminance = new byte[width * height];
            for (int y = 0; y < height; y++) {
                int offset = base + y * row;
                if (pixel == 1) { buffer.position(offset); buffer.get(luminance, y * width, width); }
                else for (int x = 0; x < width; x++) luminance[y * width + x] = buffer.get(offset + x * pixel);
            }
            // Decode the original luminance plane. Preview is a small grayscale copy.
            int step = Math.max(1, Math.max(width, height) / 480);
            int pw = width / step, ph = height / step;
            int[] colors = new int[pw * ph];
            for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) {
                int l = luminance[(y * step) * width + x * step] & 255;
                colors[y * pw + x] = 0xff000000 | l << 16 | l << 8 | l;
            }
            Bitmap bitmap = Bitmap.createBitmap(colors, pw, ph, Bitmap.Config.ARGB_8888);
            int angle = rotation;
            runOnUiThread(() -> { if (request == generation && !done) preview.show(bitmap, angle); });
            try {
                String payload = reader.decodeWithState(new BinaryBitmap(new HybridBinarizer(
                    new PlanarYUVLuminanceSource(luminance, width, height, 0, 0, width, height, false)))).getText();
                PairingQr.parse(payload);
                cameraState = "validated QR"; Log.i(TAG, "Validated pairing QR");
                diagnostics.event("qr_scan", "validated", 0, null);
                runOnUiThread(() -> {
                    if (request != generation || done || !resumed) return;
                    done = true; setResult(RESULT_OK, new Intent().putExtra("pairing", payload)); finish();
                });
            } catch (IllegalArgumentException ignored) {
                if (!invalidCodeSeen) {
                    invalidCodeSeen = true;
                    diagnostics.event("qr_scan", "not_maya_code", 0, null);
                }
            } catch (com.google.zxing.ReaderException ignored) {
                // Keep scanning until a QR code appears.
            } finally { reader.reset(); }
        } catch (IllegalStateException | IndexOutOfBoundsException ignored) {
            // A camera may close while a final frame is in flight.
        }
    }
}
