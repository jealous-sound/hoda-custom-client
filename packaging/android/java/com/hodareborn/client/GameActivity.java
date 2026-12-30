package com.hodareborn.client;

import android.app.NativeActivity;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.os.Bundle;
import android.system.ErrnoException;
import android.system.Os;
import android.view.View;
import android.view.Window;
import java.nio.charset.StandardCharsets;
import java.util.Locale;

public final class GameActivity extends NativeActivity {
    private static final String DEBUG_VARIABLE_PREFIX = "HOD_";
    private static final int HIDDEN_BARS = View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION;
    private static final int LAYOUT_BEHIND_BARS = View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION;
    private static final int FILLED_SCREEN = HIDDEN_BARS | LAYOUT_BEHIND_BARS;

    static {
        System.loadLibrary("hoda");
    }

    private TextBar textBar;

    native void textTyped(byte[] text, int revision);

    native void textBarEnded(boolean submitted);

    static void hideBarsKeepingRoomForKeyboard(Window window) {
        window.getDecorView().setSystemUiVisibility(HIDDEN_BARS);
    }

    private static void fillScreen(Window window) {
        window.getDecorView().setSystemUiVisibility(FILLED_SCREEN);
    }

    @Override
    protected void onCreate(Bundle savedState) {
        if ((getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0) takeDebugVariables(getIntent());
        textBar = new TextBar(this);
        super.onCreate(savedState);
        fillScreen(getWindow());
        getWindow().getDecorView().getViewTreeObserver().addOnPreDrawListener(this::fillScreenAgainIfSystemUndidIt);
    }

    private boolean fillScreenAgainIfSystemUndidIt() {
        if (getWindow().getDecorView().getSystemUiVisibility() != FILLED_SCREEN) fillScreen(getWindow());
        return true;
    }

    @Override
    public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (focused) fillScreen(getWindow());
    }

    @Override
    protected void onDestroy() {
        textBar.hide();
        super.onDestroy();
    }

    private static void takeDebugVariables(Intent intent) {
        Bundle extras = intent.getExtras();
        if (extras == null) return;
        for (String name : extras.keySet()) {
            String value = extras.getString(name);
            if (!name.startsWith(DEBUG_VARIABLE_PREFIX) || value == null) continue;
            try {
                Os.setenv(name, value, true);
            } catch (ErrnoException failure) {
                throw new IllegalArgumentException(name, failure);
            }
        }
    }

    String preferredLanguage() {
        return Locale.getDefault().toLanguageTag();
    }

    void sendToBack() {
        runOnUiThread(() -> moveTaskToBack(true));
    }

    void showTextBar(
            byte[] text, byte[] hint, int seenRevision, boolean masked, boolean digitsOnly, boolean prose) {
        String shown = new String(text, StandardCharsets.UTF_8);
        String label = new String(hint, StandardCharsets.UTF_8);
        int inputType = TextBar.inputType(masked, digitsOnly, prose);
        runOnUiThread(() -> textBar.show(shown, label, seenRevision, inputType));
    }

    void hideTextBar() {
        runOnUiThread(textBar::hide);
    }
}
