package org.danielmarius.maya;

import android.content.Context;
import org.json.JSONObject;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.TimeZone;

// Private, bounded, append-only diagnostics. Never record prompts, audio, URLs,
// pairing codes, certificate pins, tokens or exception messages.
final class Diagnostics {
    private final File directory;
    Diagnostics(Context context) { directory = new File(context.getFilesDir(), "diagnostics"); }
    private static File part(File dir, int index) { return new File(dir, String.format(Locale.US, "events-%02d.jsonl", index)); }
    private static String timestamp() {
        SimpleDateFormat format = new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss.SSS'Z'", Locale.US);
        format.setTimeZone(TimeZone.getTimeZone("UTC")); return format.format(new Date());
    }
    synchronized void event(String operation, String outcome, long elapsed, Throwable error) {
        try {
            if (!directory.isDirectory() && !directory.mkdirs()) return;
            JSONObject item = new JSONObject().put("time", timestamp()).put("operation", operation)
                .put("outcome", outcome).put("elapsed_ms", Math.max(0, elapsed));
            if (error != null) {
                Throwable cause = error;
                for (int i = 0; i < 5 && cause.getCause() != null && cause.getCause() != cause; i++) cause = cause.getCause();
                item.put("error", cause.getClass().getSimpleName());
                org.json.JSONArray frames = new org.json.JSONArray();
                for (StackTraceElement frame : cause.getStackTrace()) {
                    if (frame.getClassName().startsWith("org.danielmarius.maya.") && frames.length() < 5)
                        frames.put(frame.getClassName() + "." + frame.getMethodName() + ":" + frame.getLineNumber());
                }
                item.put("frames", frames);
            }
            byte[] line = (item.toString() + "\n").getBytes(StandardCharsets.UTF_8);
            for (int i = 0; i < 32; i++) {
                File file = part(directory, i);
                if (file.length() + line.length > 512 * 1024) continue;
                try (FileOutputStream out = new FileOutputStream(file, true)) { out.write(line); }
                return;
            }
        } catch (Exception ignored) { /* Diagnostics must not interrupt chat. */ }
    }
    synchronized void export(java.io.OutputStream out, String version) throws IOException {
        out.write(("Maya Mobile diagnostics " + version + "\n").getBytes(StandardCharsets.UTF_8));
        byte[] buffer = new byte[8192];
        for (int i = 0; i < 32; i++) {
            File file = part(directory, i);
            if (!file.isFile()) continue;
            try (java.io.FileInputStream in = new java.io.FileInputStream(file)) {
                int n; while ((n = in.read(buffer)) != -1) out.write(buffer, 0, n);
            }
        }
    }
}
