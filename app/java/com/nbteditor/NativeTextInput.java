package com.nbteditor;

import android.app.Activity;
import android.content.Context;
import android.graphics.Color;
import android.text.InputType;
import android.text.TextWatcher;
import android.widget.EditText;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * Jembatan IME untuk UI native: EditText 1x1 px yang transparan tetapi bisa
 * menerima fokus, sehingga keyboard bawaan perangkat dipakai untuk semua field
 * teks (nilai NBT, nama tag, rename, filter, ketebalan layer).
 *
 * Setiap perubahan teks diteruskan ke native lewat
 * MainActivity.onNativeTextChanged(String). Tidak ada keyboard gambar sendiri.
 */
public final class NativeTextInput {
    private static Activity sActivity;
    private static EditText sEdit;
    private static TextWatcher sWatcher;

    private NativeTextInput() {}

    public static void attach(Activity activity) {
        sActivity = activity;
    }

    /** Hapus view lama saat Activity dihancurkan/dibuat ulang (rotasi, process death). */
    public static void detach() {
        final Activity activity = sActivity;
        sActivity = null;
        if (activity == null) return;
        activity.runOnUiThread(new Runnable() {
            @Override public void run() {
            try {
                if (sEdit != null) {
                    InputMethodManager imm = (InputMethodManager)
                            activity.getSystemService(Context.INPUT_METHOD_SERVICE);
                    if (imm != null) imm.hideSoftInputFromWindow(sEdit.getWindowToken(), 0);
                    if (sWatcher != null) sEdit.removeTextChangedListener(sWatcher);
                    ViewParent p = sEdit.getParent();
                    if (p instanceof ViewGroup) ((ViewGroup) p).removeView(sEdit);
                }
            } catch (Throwable ignored) { }
            sEdit = null;
            sWatcher = null;
            }
        });
    }

    public static void begin(String initial, boolean numeric, boolean multiline) {
        final Activity activity = sActivity;
        if (activity == null) return;
        final String text = initial == null ? "" : initial;
        final boolean isNumeric = numeric, isMultiline = multiline;
        activity.runOnUiThread(new Runnable() {
            @Override public void run() {
            try {
                // Activity bisa dibuat ulang (rotasi/process death). EditText
                // lama masih menempel ke Window yang sudah mati — IME tidak
                // akan pernah muncul. Buat ulang bila konteksnya berbeda.
                if (sEdit != null && sEdit.getContext() != activity) {
                    try {
                        if (sWatcher != null) sEdit.removeTextChangedListener(sWatcher);
                        ViewParent p = sEdit.getParent();
                        if (p instanceof ViewGroup) ((ViewGroup) p).removeView(sEdit);
                    } catch (Throwable ignored) { }
                    sEdit = null; sWatcher = null;
                }
                if (sEdit == null) {
                    sEdit = new EditText(activity) {
                        @Override protected void onSelectionChanged(int selStart, int selEnd) {
                            super.onSelectionChanged(selStart, selEnd);
                            try { MainActivity.onNativeSelectionChanged(selStart, selEnd); }
                            catch (Throwable ignored) { }
                        }
                    };
                    sEdit.setBackgroundColor(Color.TRANSPARENT);
                    sEdit.setTextColor(Color.TRANSPARENT);
                    sEdit.setCursorVisible(false);
                    // Tetap VISIBLE dan focusable: IME tidak akan muncul untuk
                    // view GONE/invisible.
                    FrameLayout.LayoutParams lp =
                            new FrameLayout.LayoutParams(1, 1);
                    activity.addContentView(sEdit, lp);
                    sWatcher = new TextWatcher() {
                        @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
                        @Override public void afterTextChanged(android.text.Editable s) {}
                        @Override public void onTextChanged(CharSequence s, int start, int before, int count) {
                            MainActivity.onNativeTextChanged(s.toString());
                        }
                    };
                    sEdit.addTextChangedListener(sWatcher);
                }
                // Re-entering an already-open field (e.g. user repositioning
                // the cursor to delete in middle/front) must NOT `setText`
                // again + `setSelection(0,len)`. That reset destroys cursor
                // + selection + in-progress edit; preserve them.
                boolean wasFocused = sEdit.hasFocus();
                String current = sEdit.getText().toString();
                boolean alreadyEditing = wasFocused && current.equals(text);
                if (alreadyEditing) {
                    sEdit.requestFocus();
                    InputMethodManager imm = (InputMethodManager)
                            activity.getSystemService(Context.INPUT_METHOD_SERVICE);
                    if (imm != null) imm.showSoftInput(sEdit, InputMethodManager.SHOW_IMPLICIT);
                    return;
                }
                sEdit.removeTextChangedListener(sWatcher);
                int type = isNumeric
                        ? InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_FLAG_SIGNED |
                          InputType.TYPE_NUMBER_FLAG_DECIMAL
                        : InputType.TYPE_CLASS_TEXT |
                          (isMultiline ? InputType.TYPE_TEXT_FLAG_MULTI_LINE : 0);
                sEdit.setInputType(type);
                sEdit.setSingleLine(!isMultiline);
                sEdit.setImeOptions(isMultiline ? EditorInfo.IME_ACTION_NONE
                                                : EditorInfo.IME_ACTION_DONE);
                if (!current.equals(text)) {
                    sEdit.setText(text);
                }
                // Select all ONLY when starting fresh; preserve cursor +
                // selection when re-entering an already-editing field.
                if (!wasFocused) {
                    // Do NOT `setSelection(0,length)` (full-select): pressing
                    // any key would erase current value. Put caret at end on
                    // first focus; rendered tap / arrow keys can move to
                    // middle/front. Re-enter `alreadyEditing` preserves.
                    sEdit.setSelection(sEdit.length());
                }
                sEdit.addTextChangedListener(sWatcher);
                sEdit.setVisibility(View.VISIBLE);
                sEdit.requestFocus();
                InputMethodManager imm = (InputMethodManager)
                        activity.getSystemService(Context.INPUT_METHOD_SERVICE);
                if (imm != null) imm.showSoftInput(sEdit, InputMethodManager.SHOW_IMPLICIT);
                sEdit.setOnEditorActionListener(new TextView.OnEditorActionListener() {
                    @Override public boolean onEditorAction(TextView v, int actionId,
                                                            android.view.KeyEvent ev) {
                        if (actionId == EditorInfo.IME_ACTION_DONE) {
                            end();
                            return true;
                        }
                        return false;
                    }
                });
            } catch (Throwable ignored) {
                // Jangan pernah biarkan kegagalan IME merusak UI native.
            }
            }
        });
    }

    /** Set cursor / selection inside currently editing value; clamp to length. */
    public static void requestSelection(int start, int end) {
        final Activity activity = sActivity;   // unused, keep symmetry
        if (activity == null) return;
        activity.runOnUiThread(new Runnable() {
            @Override public void run() {
                try {
                    if (sEdit == null) return;
                    int len = sEdit.length();
                    int s0 = Math.max(0, Math.min(start, len));
                    int e0 = Math.max(0, Math.min(end, len));
                    sEdit.requestFocus();
                    sEdit.setSelection(s0, e0);
                } catch (Throwable ignored) { }
            }
        });
    }

    public static void end() {
        final Activity activity = sActivity;
        if (activity == null) return;
        activity.runOnUiThread(new Runnable() {
            @Override public void run() {
            try {
                if (sEdit == null) return;
                InputMethodManager imm = (InputMethodManager)
                        activity.getSystemService(Context.INPUT_METHOD_SERVICE);
                if (imm != null) imm.hideSoftInputFromWindow(sEdit.getWindowToken(), 0);
                // Jangan kirim teks kosong ke native saat membersihkan field.
                if (sWatcher != null) sEdit.removeTextChangedListener(sWatcher);
                sEdit.setText("");
                if (sWatcher != null) sEdit.addTextChangedListener(sWatcher);
                sEdit.clearFocus();
            } catch (Throwable ignored) { }
            }
        });
    }
}
