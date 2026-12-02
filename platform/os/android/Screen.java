package net.pokemonxdpc.port;

import android.app.Activity;
import android.content.Context;
import android.os.Build;
import android.os.PowerManager;
import android.util.Log;
import android.view.Display;
import android.view.Window;
import android.view.WindowManager;

/**
 * How the game's window asks the phone for steady speed and a matching refresh rate (docs/ANDROID.md "Sustained performance and the
 * refresh rate"; platform/video/android_display.cpp calls these). Presentation only: the game itself is never touched.
 * Window changes are made on the UI thread (Android requires it); the answers are given at once.
 */
public class Screen {
    private static final String TAG = "XDscreen";

    /** Sustained performance mode (steady clocks instead of bursts that heat up and then slow down). "on", "unsupported" or "error: ...". */
    public static String sustained(final Activity activity) {
        try {
            PowerManager power = (PowerManager) activity.getSystemService(Context.POWER_SERVICE);
            if (power == null || !power.isSustainedPerformanceModeSupported()) {
                return "unsupported";
            }
            activity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    try {
                        Window window = activity.getWindow();
                        if (window != null) window.setSustainedPerformanceMode(true);
                    } catch (Exception e) {
                        Log.e(TAG, "setSustainedPerformanceMode", e);
                    }
                }
            });
            return "on";
        } catch (Exception e) {
            return "error: " + e;
        }
    }

    /**
     * Android 9 and 10 (no Surface.setFrameRate): when the screen's refresh rate is not a whole multiple of `wanted` (Hz), asks for the mode of
     * the same size whose rate is the lowest whole multiple of it (preferredDisplayModeId). Returns what was done, in plain words.
     */
    public static String preferMode(final Activity activity, float wanted) {
        try {
            if (wanted <= 0f) return "no request";
            Display display = activity.getWindowManager().getDefaultDisplay();
            Display.Mode now = display.getMode();
            if (isMultiple(now.getRefreshRate(), wanted)) {
                return "kept: the screen is at " + now.getRefreshRate() + " Hz, a multiple of " + wanted;
            }
            Display.Mode best = null;
            for (Display.Mode m : display.getSupportedModes()) {
                if (m.getPhysicalWidth() != now.getPhysicalWidth() || m.getPhysicalHeight() != now.getPhysicalHeight()) continue;
                if (!isMultiple(m.getRefreshRate(), wanted)) continue;
                if (best == null || m.getRefreshRate() < best.getRefreshRate()) best = m;
            }
            if (best == null) {
                return "kept: the screen is at " + now.getRefreshRate() + " Hz and has no mode at a multiple of " + wanted;
            }
            final int id = best.getModeId();
            activity.runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    try {
                        Window window = activity.getWindow();
                        WindowManager.LayoutParams params = window.getAttributes();
                        params.preferredDisplayModeId = id;
                        window.setAttributes(params);
                    } catch (Exception e) {
                        Log.e(TAG, "preferredDisplayModeId", e);
                    }
                }
            });
            return "asked for the screen mode at " + best.getRefreshRate() + " Hz (was " + now.getRefreshRate() + " Hz)";
        } catch (Exception e) {
            return "error: " + e;
        }
    }

    private static boolean isMultiple(float rate, float wanted) {
        if (rate < wanted * 0.99f) return false;
        float times = rate / wanted;
        return Math.abs(times - Math.round(times)) < 0.01f * Math.round(times);
    }

    /** The system's API level (for the log). */
    public static int api() {
        return Build.VERSION.SDK_INT;
    }
}
