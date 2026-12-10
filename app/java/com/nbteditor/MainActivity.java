package com.nbteditor;

import android.app.NativeActivity;
import android.os.Bundle;

/**
 * NativeActivity with one Java override: BACK must be routed to our native
 * dispatcher instead of finishing the task.  The reference app uses an
 * OnBackPressedCallback for exactly this (w.a).
 *
 * All UI/logic stays in libnbt.so; this class only forwards the system BACK
 * key and reports whether native handled it.
 */
public class MainActivity extends NativeActivity {

    private static MainActivity sSelf;

    static {
        System.loadLibrary("nbt");
    }

    /** Returns true when native code consumed BACK (drawer/dialog/editor/home). */
    public static native boolean onBackPressedNative();

    /** Lokasi getExternalFilesDir(null), dipakai native untuk export.mcworld. */
    public static native void setExternalFilesDirNative(String path);

    /** Dipanggil dari thread render native. 0 = Minecraft menerima file. */
    public static int openInMinecraft(String fileName) {
        return FilePickerActivity.openInMinecraft(fileName);
    }

    /** Jembatan write-back SAF. Dipanggil lewat class ref yang di-cache di
     *  onCreate — FindClass dari thread native tidak aman di OEM ROM. */
    public static boolean writeBytes(String uri, byte[] bytes) {
        return FilePickerActivity.writeBytes(uri, bytes);
    }

    /** Place cursor/selection in the currently-editing value. */
    public static void requestSelection(int start, int end) {
        final MainActivity self = sSelf;
        if (self == null) return;
        self.runOnUiThread(new Runnable() {
            @Override public void run() { NativeTextInput.requestSelection(start, end); }
        });
    }

    /** Rendered caret mirror. */
    public static native void onNativeSelectionChanged(int start, int end);

    /** Diteruskan dari EditText transparan (keyboard bawaan perangkat). */
    public static native void onNativeTextChanged(String text);

    public static void beginTextInput(String initial, boolean numeric, boolean multiline) {
        NativeTextInput.begin(initial, numeric, multiline);
    }

    public static void endTextInput() {
        NativeTextInput.end();
    }

    @Override
    public void onBackPressed() {
        boolean handled = false;
        try {
            handled = onBackPressedNative();
        } catch (Throwable ignored) {
            // Never let a bridge failure crash the native process.
        }
        if (!handled) super.onBackPressed();
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        sSelf = this;
        // Dibutuhkan FilePickerActivity.openInMinecraft() walau SAF picker
        // belum pernah dibuka (misal langsung memilih "Open in Minecraft").
        FilePickerActivity.sContext = getApplicationContext();
        // Referensi memakai getExternalFilesDir(null)/export.mcworld agar
        // FileProvider dapat memberikannya ke Minecraft tanpa izin penyimpanan.
        try {
            setExternalFilesDirNative(getExternalFilesDir(null).getAbsolutePath());
        } catch (Throwable ignored) {
        }
        NativeTextInput.attach(this);
    }

    @Override
    protected void onDestroy() {
        if (sSelf == this) sSelf = null;
        // Tutup keyboard sebelum Activity hilang; mencegah IME mengirim teks
        // ke native setelah state dibebaskan.
        NativeTextInput.detach();
        super.onDestroy();
    }
}
