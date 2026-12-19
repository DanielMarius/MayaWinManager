package org.danielmarius.maya;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.SurfaceTexture;
import android.hardware.Camera;
import android.os.Bundle;
import android.view.TextureView;
import android.view.Gravity;
import android.widget.FrameLayout;
import android.widget.TextView;
import com.google.zxing.BinaryBitmap;
import com.google.zxing.MultiFormatReader;
import com.google.zxing.PlanarYUVLuminanceSource;
import com.google.zxing.Result;
import com.google.zxing.common.HybridBinarizer;

// The camera stays local. Only a validated pairing payload is returned to the caller.
@SuppressWarnings("deprecation")
public final class PairQrActivity extends Activity implements TextureView.SurfaceTextureListener {
    private Camera camera;
    private TextureView preview;
    private int width, height, frames;
    private boolean done, resumed;
    private final MultiFormatReader reader = new MultiFormatReader();
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        FrameLayout root = new FrameLayout(this);
        preview = new TextureView(this); preview.setSurfaceTextureListener(this);
        root.addView(preview, new FrameLayout.LayoutParams(-1,-1));
        TextView hint = new TextView(this); hint.setText("Point at the pairing QR on your PC");
        hint.setGravity(Gravity.CENTER); hint.setTextColor(0xffffffff); hint.setBackgroundColor(0xaa101320);
        root.addView(hint,new FrameLayout.LayoutParams(-1,dp(54),Gravity.BOTTOM)); setContentView(root);
    }
    private int dp(int n) { return Math.round(n * getResources().getDisplayMetrics().density); }
    @Override protected void onResume() {
        super.onResume(); resumed = true;
        if (checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[]{Manifest.permission.CAMERA}, 21);
        else open();
    }
    @Override public void onRequestPermissionsResult(int code,String[] p,int[] g) {
        super.onRequestPermissionsResult(code,p,g);
        if(code == 21) { if(g.length > 0 && g[0] == PackageManager.PERMISSION_GRANTED) open(); else finish(); }
    }
    @Override protected void onPause() { resumed=false; closeCamera(); super.onPause(); }
    private void closeCamera() {
        if(camera != null) { try { camera.setPreviewCallback(null); camera.stopPreview(); } catch(Exception ignored) {}
            camera.release(); camera=null; }
    }
    private void open() {
        if (!resumed || done || camera != null || !preview.isAvailable() ||
            checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) return;
        try {
            camera=Camera.open();
            Camera.Parameters params=camera.getParameters();
            Camera.Size size=params.getPreviewSize(); width=size.width; height=size.height;
            camera.setDisplayOrientation(90); camera.setPreviewTexture(preview.getSurfaceTexture());
            camera.setPreviewCallback((data,source) -> {
                if(done || data == null || (++frames % 5) != 0) return;
                try {
                    PlanarYUVLuminanceSource image = new PlanarYUVLuminanceSource(data,width,height,0,0,width,height,false);
                    Result result=reader.decodeWithState(new BinaryBitmap(new HybridBinarizer(image)));
                    String payload=result.getText(); PairingQr.parse(payload);
                    done=true; runOnUiThread(() -> {
                        closeCamera(); setResult(RESULT_OK,new Intent().putExtra("pairing",payload)); finish();
                    });
                } catch(Exception ignored) {} finally { reader.reset(); }
            });
            camera.startPreview();
        } catch(Exception e) { closeCamera(); finish(); }
    }
    @Override public void onSurfaceTextureAvailable(SurfaceTexture s,int w,int h) { open(); }
    @Override public void onSurfaceTextureSizeChanged(SurfaceTexture s,int w,int h) {}
    @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture s) { closeCamera(); return true; }
    @Override public void onSurfaceTextureUpdated(SurfaceTexture s) {}
}
