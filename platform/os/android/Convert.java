package net.pokemonxdpc.port;

import android.Manifest;
import android.app.Activity;
import android.app.Application;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.IBinder;
import android.util.Log;

import java.io.File;

/**
 * A long conversion on the phone (docs/ANDROID.md "The Gen 5-7 pack on the phone"): a foreground service with a progress notification, so
 * Android does not end the app when the screen turns off or the player leaves it. The converter itself runs on a thread of the app's main
 * process (launcher/launcher_sys_android.cpp); this service only keeps the process important and shows the progress. The notification's Stop
 * button writes files/convert_cancel, which the converter's helper thread (platform/os/android_convert.cpp) turns into the same Cancel as the
 * launcher's button. Called from native code.
 */
public class Convert extends Service {
    private static final String TAG = "XDconvert";
    private static final String CHANNEL = "convert";
    private static final String CHANNEL_TAP = "convert_tap";
    private static final String CHANNEL_DONE = "convert_done";
    private static final int ID = 4701, ID_TAP = 4702, ID_DONE = 4703;
    private static final String ACTION_STOP = "net.pokemonxdpc.port.CONVERT_STOP";
    private static Context app;
    private static volatile String title = "";
    private static volatile String text = "";
    private static volatile int percent = -1;
    private static volatile int started = 0;      // this process's screens that are on screen (Android refuses to start a screen of the app when none is)
    private static boolean watching = false;
    // A short conversion (a mod's make script: well under a second) can end before Android has run onStartCommand. Stopping the service
    // then, before it called startForeground, makes Android end the whole app (ForegroundServiceDidNotStartInTimeException; seen on the
    // emulator in 0.9.5 with the Safari Zone installed from the Browse tab). So end() only stops a service that is in the foreground; one
    // that is not there yet stops itself right after startForeground (onStartCommand).
    private static final Object lock = new Object();
    private static boolean foreground = false;
    private static boolean endAsked = false;

    /** True while one of the app's screens in this process is on screen (the converter opens its drawing screen only then). */
    public static boolean visible() {
        return started > 0;
    }

    /** Called by the converter: starts the service (and asks for the notification permission once). Returns "" when started, else why not. */
    public static String begin(Activity activity, String titleText, String firstText) {
        try {
            app = activity.getApplicationContext();
            if (!watching) {
                watching = true;
                started = 1; // (called from the screen that is on screen now)
                ((Application) app).registerActivityLifecycleCallbacks(new Application.ActivityLifecycleCallbacks() {
                    public void onActivityStarted(Activity a) { started++; }
                    public void onActivityStopped(Activity a) { started--; }
                    public void onActivityCreated(Activity a, Bundle b) {}
                    public void onActivityResumed(Activity a) {}
                    public void onActivityPaused(Activity a) {}
                    public void onActivitySaveInstanceState(Activity a, Bundle b) {}
                    public void onActivityDestroyed(Activity a) {}
                });
            }
            title = titleText;
            text = firstText;
            percent = 0;
            new File(app.getFilesDir(), "convert_cancel").delete();
            if (Build.VERSION.SDK_INT >= 33 && activity.checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) {
                activity.requestPermissions(new String[] {Manifest.permission.POST_NOTIFICATIONS}, 4701);
            }
            Intent intent = new Intent(app, Convert.class);
            synchronized (lock) {
                foreground = false;
                endAsked = false;
            }
            if (Build.VERSION.SDK_INT >= 26) app.startForegroundService(intent);
            else app.startService(intent);
            return "";
        } catch (Exception e) {
            Log.e(TAG, "could not start the conversion service", e);
            return String.valueOf(e);
        }
    }

    /** The progress line of the notification (percent < 0: no bar). */
    public static void update(String newText, int newPercent) {
        text = newText;
        percent = newPercent;
        Context c = app;
        if (c == null) return;
        try {
            c.getSystemService(NotificationManager.class).notify(ID, build(c));
        } catch (Exception e) {
            Log.w(TAG, "update failed", e);
        }
    }

    /** The conversion is over: the service ends; a plain notification says how it went (nothing when finalText is empty). */
    public static void end(String finalText) {
        Context c = app;
        if (c == null) return;
        try {
            boolean stopNow;
            synchronized (lock) {
                endAsked = true;
                stopNow = foreground; // (not in the foreground yet: onStartCommand stops it)
            }
            if (stopNow) c.stopService(new Intent(c, Convert.class));
            NotificationManager nm = c.getSystemService(NotificationManager.class);
            nm.cancel(ID_TAP);
            if (finalText != null && !finalText.isEmpty()) {
                if (Build.VERSION.SDK_INT >= 26) nm.createNotificationChannel(new NotificationChannel(CHANNEL_DONE, "Finished", NotificationManager.IMPORTANCE_DEFAULT));
                Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(c, CHANNEL_DONE) : new Notification.Builder(c);
                b.setSmallIcon(android.R.drawable.stat_sys_download_done).setContentTitle(title).setContentText(finalText).setAutoCancel(true);
                Intent open = c.getPackageManager().getLaunchIntentForPackage(c.getPackageName());
                if (open != null) b.setContentIntent(PendingIntent.getActivity(c, 0, open, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT));
                nm.notify(ID_DONE, b.build());
            }
        } catch (Exception e) {
            Log.w(TAG, "end failed", e);
        }
    }

    /** Android did not let the converter open the drawing screen (the app is not on screen): a notification the player taps to open it. */
    public static void askTap(String message) {
        Context c = app;
        if (c == null) return;
        try {
            NotificationManager nm = c.getSystemService(NotificationManager.class);
            if (Build.VERSION.SDK_INT >= 26) nm.createNotificationChannel(new NotificationChannel(CHANNEL_TAP, "Needs you", NotificationManager.IMPORTANCE_HIGH));
            Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(c, CHANNEL_TAP) : new Notification.Builder(c);
            b.setSmallIcon(android.R.drawable.stat_notify_sync).setContentTitle(title).setContentText(message).setAutoCancel(true)
                .setContentIntent(PendingIntent.getActivity(c, 1, Draw.intent(c), PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT));
            nm.notify(ID_TAP, b.build());
        } catch (Exception e) {
            Log.w(TAG, "tap notification failed", e);
        }
    }

    private static Notification build(Context c) {
        Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(c, CHANNEL) : new Notification.Builder(c);
        b.setSmallIcon(android.R.drawable.stat_notify_sync).setContentTitle(title).setContentText(text).setOngoing(true).setOnlyAlertOnce(true);
        if (percent >= 0) b.setProgress(100, Math.min(100, percent), false);
        else b.setProgress(0, 0, true);
        Intent open = c.getPackageManager().getLaunchIntentForPackage(c.getPackageName());
        if (open != null) b.setContentIntent(PendingIntent.getActivity(c, 0, open, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT));
        Intent stop = new Intent(c, Convert.class).setAction(ACTION_STOP);
        b.addAction(new Notification.Action.Builder(null, "Stop", PendingIntent.getService(c, 2, stop, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT)).build());
        return b.build();
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        if (intent != null && ACTION_STOP.equals(intent.getAction())) {
            try {
                new File(getFilesDir(), "convert_cancel").createNewFile();
            } catch (Exception e) {
                Log.w(TAG, "cannot write the stop file", e);
            }
            return START_NOT_STICKY;
        }
        app = getApplicationContext();
        if (Build.VERSION.SDK_INT >= 26) {
            getSystemService(NotificationManager.class).createNotificationChannel(new NotificationChannel(CHANNEL, "Making packs", NotificationManager.IMPORTANCE_LOW));
        }
        Notification n = build(this);
        if (Build.VERSION.SDK_INT >= 29) startForeground(ID, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC);
        else startForeground(ID, n);
        boolean stopNow;
        synchronized (lock) {
            foreground = true;
            stopNow = endAsked; // (the conversion ended before Android got here)
        }
        if (stopNow) stopSelf();
        return START_NOT_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
