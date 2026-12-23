package org.danielmarius.maya;

import android.app.ActivityManager;
import android.app.Application;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;

/** Record only bounded, redacted failure metadata for this app. */
public final class MayaApplication extends Application {
    @Override public void onCreate() {
        super.onCreate();
        Diagnostics diagnostics = new Diagnostics(this);
        Thread.UncaughtExceptionHandler previous = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((thread, error) -> {
            try { diagnostics.event("process", "uncaught", 0, error); }
            finally { if (previous != null) previous.uncaughtException(thread, error); }
        });
        if (Build.VERSION.SDK_INT >= 30) {
            try { recordPreviousExits(diagnostics); }
            catch (RuntimeException ignored) { /* Startup must remain available. */ }
        }
    }

    @android.annotation.TargetApi(30)
    static String exitOutcome(int reason) {
        switch (reason) {
            case ApplicationExitInfo.REASON_CRASH: return "java_crash";
            case ApplicationExitInfo.REASON_CRASH_NATIVE: return "native_crash";
            case ApplicationExitInfo.REASON_ANR: return "anr";
            case ApplicationExitInfo.REASON_LOW_MEMORY: return "low_memory";
            default: return "";
        }
    }

    @android.annotation.TargetApi(30)
    private void recordPreviousExits(Diagnostics diagnostics) {
        ActivityManager manager = (ActivityManager)getSystemService(Context.ACTIVITY_SERVICE);
        if (manager == null) return;
        SharedPreferences prefs = getSharedPreferences("exit_diagnostics", MODE_PRIVATE);
        long last = prefs.getLong("last_timestamp", 0), newest = last;
        for (ApplicationExitInfo exit : manager.getHistoricalProcessExitReasons(getPackageName(), 0, 8)) {
            String process = exit.getProcessName();
            if (process == null || (!process.equals(getPackageName()) && !process.startsWith(getPackageName() + ":")) ||
                exit.getTimestamp() <= last) continue;
            newest = Math.max(newest, exit.getTimestamp());
            String outcome = exitOutcome(exit.getReason());
            if (!outcome.isEmpty()) diagnostics.event("process_exit", outcome, 0, null);
        }
        if (newest > last) prefs.edit().putLong("last_timestamp", newest).apply();
    }
}
