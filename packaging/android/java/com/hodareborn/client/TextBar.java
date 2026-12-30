package com.hodareborn.client;

import android.app.Dialog;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import java.nio.charset.StandardCharsets;

final class TextBar implements TextWatcher {
    private static final int OTHER_FIELD = -1;
    private static final int PADDING_DP = 8;
    private static final float TEXT_SP = 20f;

    private final class Input extends EditText {
        Input() {
            super(dialog.getContext());
        }

        @Override
        public boolean onKeyPreIme(int keyCode, KeyEvent event) {
            if (keyCode != KeyEvent.KEYCODE_BACK) return super.onKeyPreIme(keyCode, event);
            if (event.getAction() == KeyEvent.ACTION_UP) end(false);
            return true;
        }
    }

    private final GameActivity activity;
    private Dialog dialog;
    private Input input;
    private int revision;
    private boolean replacing;

    TextBar(GameActivity activity) {
        this.activity = activity;
    }

    void show(String text, String label, int seenRevision, int inputType) {
        if (activity.isFinishing()) return;
        if (dialog == null) build();
        boolean otherField = seenRevision == OTHER_FIELD;
        boolean typedSince = seenRevision != revision;
        boolean composing = BaseInputConnection.getComposingSpanStart(input.getText()) >= 0;
        if (!otherField && (typedSince || composing)) return;
        if (otherField) clearFor(label, inputType);
        if (!input.getText().toString().equals(text)) replace(text);
        if (!dialog.isShowing()) dialog.show();
        GameActivity.hideBarsKeepingRoomForKeyboard(dialog.getWindow());
        input.requestFocus();
    }

    void hide() {
        if (dialog != null) dialog.dismiss();
    }

    private void clearFor(String label, int inputType) {
        replace("");
        replacing = true;
        input.setInputType(inputType);
        input.setHint(label);
        replacing = false;
    }

    private void replace(String text) {
        replacing = true;
        input.setText(text);
        input.setSelection(input.length());
        replacing = false;
    }

    private void end(boolean submitted) {
        activity.textBarEnded(submitted);
        if (!submitted) hide();
    }

    static int inputType(boolean masked, boolean digitsOnly, boolean prose) {
        if (digitsOnly) return InputType.TYPE_CLASS_NUMBER;
        if (masked) return InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD;
        if (prose) return InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES;
        return InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
    }

    private void build() {
        dialog = new Dialog(activity, R.style.TextBarTheme);
        dialog.setCanceledOnTouchOutside(false);
        dialog.setOnCancelListener(cancelled -> end(false));
        input = new Input();
        input.setTextSize(TEXT_SP);
        input.setTextColor(activity.getColor(R.color.text_bar_text));
        input.setHintTextColor(activity.getColor(R.color.text_bar_hint));
        input.setSingleLine(true);
        input.setImeOptions(
                EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN);
        input.addTextChangedListener(this);
        input.setOnEditorActionListener((view, action, event) -> {
            boolean released = event != null && event.getAction() == KeyEvent.ACTION_UP;
            if (!released) end(true);
            return true;
        });
        Button done = new Button(dialog.getContext());
        done.setText(R.string.text_bar_done);
        done.setOnClickListener(view -> end(true));
        dialog.setContentView(row(done));
        placeAboveKeyboard(dialog.getWindow());
    }

    private LinearLayout row(Button done) {
        int padding = Math.round(PADDING_DP * activity.getResources().getDisplayMetrics().density);
        LinearLayout row = new LinearLayout(dialog.getContext());
        row.setPadding(padding, padding, padding, padding);
        row.setBackgroundColor(activity.getColor(R.color.text_bar_background));
        row.addView(input, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        row.addView(done, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        return row;
    }

    private static void placeAboveKeyboard(Window window) {
        window.setGravity(Gravity.BOTTOM);
        window.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        window.addFlags(WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL);
        window.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE
                | WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
    }

    @Override
    public void beforeTextChanged(CharSequence text, int start, int count, int after) {
    }

    @Override
    public void onTextChanged(CharSequence text, int start, int before, int count) {
    }

    @Override
    public void afterTextChanged(Editable text) {
        if (replacing) return;
        revision++;
        activity.textTyped(text.toString().getBytes(StandardCharsets.UTF_8), revision);
    }
}
