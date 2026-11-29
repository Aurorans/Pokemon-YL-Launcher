package net.pokemonxdpc.port;

import android.content.Context;
import android.content.Intent;
import android.os.Bundle;
import android.os.Process;
import android.util.Log;
import android.view.WindowManager;

import dev.encounter.borealis.BorealisActivity;

/**
 * The game, started in a process of its own for the Gen 5-7 pack made on the phone (docs/ANDROID.md "The Gen 5-7 pack on the phone"): the
 * converter lives in the app's main process and cannot run the game in it (the game keeps its state in the process), so it asks for this
 * screen (manifest: android:process=":draw"). It is the same app screen as the game's own (BorealisActivity: the same native program); the
 * program sees that its process is the ":draw" one, reads the settings the converter left (files/xd_draw_env.txt: the pictures to draw) and
 * draws them; when the game ends this screen is closed and its process ends with it. Called from native code (platform/os/android_convert.cpp).
 */
public class Draw extends BorealisActivity {
    private static final String TAG = "XDdraw";

    /** The intent that opens this screen (the converter's start, and the notification the player taps when Android did not allow the start). */
    public static Intent intent(Context context) {
        Intent intent = new Intent(context, Draw.class);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_NO_ANIMATION | Intent.FLAG_ACTIVITY_MULTIPLE_TASK);
        return intent;
    }

    /** Called by the converter: opens the screen; returns "" when it was asked for, else why not. */
    public static String begin(Context context) {
        try {
            context.startActivity(intent(context));
            return "";
        } catch (Exception e) {
            Log.e(TAG, "could not open the drawing screen", e);
            return String.valueOf(e);
        }
    }

    @Override
    protected void onCreate(Bundle state) {
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        super.onCreate(state);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) {
            // the drawing is over: the process goes too (it would stay cached, holding the game's memory, and the converter waits for it to end)
            Process.killProcess(Process.myPid());
        }
    }
}
