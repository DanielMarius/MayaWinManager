package org.danielmarius.maya;

import android.app.Service;
import android.content.Intent;
import android.os.IBinder;

/** Isolated device-proof process only. Never included in the production APK. */
public final class CrashProofService extends Service {
    @Override public IBinder onBind(Intent intent) { return null; }
    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        throw new IllegalStateException("private-crash-marker");
    }
}
