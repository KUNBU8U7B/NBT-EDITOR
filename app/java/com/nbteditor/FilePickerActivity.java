package com.nbteditor;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Locale;

/**
 * Thin SAF bridge.  The application itself is pure native C++; this Activity
 * exists only to run the OS file manager (ACTION_GET_CONTENT / chooser) and to
 * hand the picked bytes back to libnbt through a static native callback.
 *
 * It holds no UI of its own (translucent theme) and finishes immediately after
 * the result is forwarded, so the user sees the system file manager and then
 * returns straight to the native screen.
 */
public class FilePickerActivity extends Activity {

    public static final String EXTRA_MODE = "nbt_picker_mode";

    // Keep in sync with PickerMode in main.native.cpp
    public static final int MODE_IMPORT_WORLD = 0;
    public static final int MODE_OPEN_NBT = 1;

    private static final int REQUEST_PICK = 1001;

    static {
        System.loadLibrary("nbt");
    }

    /** Implemented in libnbt.so. Runs on the Android main thread. */
    public static native void onFilePicked(int mode, int resultCode,
                                           String path, String displayName, String uri);

    /** Write back to the document the user picked (ACTION_OPEN_DOCUMENT grant). */
    public static boolean writeBytes(String uriStr, byte[] data) {
        if (uriStr == null || uriStr.isEmpty()) return false;
        try {
            if (sContext == null) return false;
            android.content.ContentResolver cr = sContext.getContentResolver();
            java.io.OutputStream os = cr.openOutputStream(android.net.Uri.parse(uriStr));
            if (os == null) return false;
            try { os.write(data); os.flush(); } finally { os.close(); }
            return true;
        } catch (Throwable t) {
            return false;
        }
    }

    private int mode = MODE_IMPORT_WORLD;
    private static boolean sLaunched = false;
    private static String sUri = "";
    static Context sContext = null;

    // Status dikirim balik ke native supaya pesan sukses hanya muncul bila
    // Minecraft benar-benar menerima Intent.
    public static final int MC_OPEN_OK = 0;
    public static final int MC_NOT_INSTALLED = 1;
    public static final int MC_BAD_FILE = 2;
    public static final int MC_CANNOT_OPEN = 3;
    public static final String MINECRAFT_PACKAGE = "com.mojang.minecraftpe";

    /**
     * Serahkan file .mcworld sementara (cache privat) ke Minecraft Bedrock.
     *
     * Mengikuti implementasi referensi: ACTION_VIEW ditujukan langsung ke
     * paket com.mojang.minecraftpe (bukan chooser generik), MIME resmi
     * application/x-mcworld, FLAG_GRANT_READ_URI_PERMISSION, dan kegagalan
     * dilaporkan balik ke native.
     */
    public static int openInMinecraft(String fileName) {
        Context ctx = sContext;
        if (ctx == null || fileName == null || fileName.isEmpty()) return MC_BAD_FILE;
        // Jangan izinkan nama melakukan path traversal keluar dari external files.
        if (fileName.contains("/") || fileName.contains("\\") || fileName.contains("..") ||
            !fileName.equals(WorldFileProvider.EXPORT_NAME)) return MC_BAD_FILE;
        try {
            // Referensi memakai getExternalFilesDir(null)/export.mcworld.
            // File di app-specific external storage bisa dibaca FileProvider
            // tanpa izin penyimpanan, dan tidak meninggalkan file di Download.
            File dir = ctx.getExternalFilesDir(null);
            if (dir == null) return MC_BAD_FILE;
            File file = new File(dir, fileName);
            if (!file.isFile() || file.length() == 0) return MC_BAD_FILE;

            Uri uri = WorldFileProvider.uriFor(ctx, file);

            // Verifikasi Uricontent yang sama persis akan dibaca MCPE: file harus
            // terbuka lewat FileProvider dan diawali tanda ZIP "PK".
            InputStream in = ctx.getContentResolver().openInputStream(uri);
            if (in == null) return MC_BAD_FILE;
            byte[] magic = new byte[2];
            int read;
            try {
                read = in.read(magic);
            } finally {
                in.close();
            }
            if (read < 2 || magic[0] != 'P' || magic[1] != 'K') return MC_BAD_FILE;

            // Referensi tidak memakai getApplicationInfo()/resolveActivity():
            // keduanya bisa menggagalkan hand-off pada ROM yang membatasi
            // package visibility walaupun Minecraft terpasang. Cukup fire the
            // explicit intent dan tangkap ActivityNotFoundException.
            Intent view = new Intent(Intent.ACTION_VIEW);
            view.setPackage(MINECRAFT_PACKAGE);
            view.setDataAndType(uri, WorldFileProvider.MIME);
            view.setFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            view.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            try {
                ctx.startActivity(view);
            } catch (ActivityNotFoundException e) {
                return MC_NOT_INSTALLED;
            }
            return MC_OPEN_OK;
        } catch (Throwable t) {
            return MC_CANNOT_OPEN;
        }
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        sContext = getApplicationContext();
        mode = getIntent().getIntExtra(EXTRA_MODE, MODE_IMPORT_WORLD);
        // Activity bisa dibuat ulang (rotasi/perubahan font) saat picker
        // terbuka. Jangan meluncurkan chooser kedua dan mengantri result yatim.
        if (savedInstanceState != null && savedInstanceState.getBoolean("launched", false)) return;

        // Device file manager. OPEN_DOCUMENT (instead of GET_CONTENT) also grants
        // write access, so "Open NBT file" can save back to the original file.
        Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        pick.addFlags(Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        pick.addCategory(Intent.CATEGORY_OPENABLE);
        pick.setType("*/*");
        pick.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {
                "application/octet-stream",
                "application/x-mcworld",
                "application/x-mctemplate",
                "application/x-mcpack",
                "application/x-mcaddon",
                "application/zip",
                "application/x-zip-compressed"
        });
        try {
            startActivityForResult(Intent.createChooser(pick, "Select a .mcworld file"),
                                   REQUEST_PICK);
            sLaunched = true;
        } catch (Throwable t) {
            // No file manager installed / chooser failed: report cancellation
            // so the native side never stays stuck in a progress state.
            deliver(RESULT_CANCELED, "", "", "");
            finish();
        }
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        outState.putBoolean("launched", sLaunched);
        outState.putInt("mode", mode);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        String path = "";
        String name = "";
        sUri = "";
        if (resultCode == RESULT_OK && data != null && data.getData() != null) {
            Uri uri = data.getData();
            sUri = uri.toString();
            try {
                getContentResolver().takePersistableUriPermission(
                        uri, Intent.FLAG_GRANT_READ_URI_PERMISSION |
                             Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
            } catch (Throwable ignored) { }
            name = displayName(uri);
            try {
                File dir = new File(getExternalFilesDir(null), "picked");
                if (!dir.exists() && !dir.mkdirs()) {
                    dir = getCacheDir();
                }
                // createTempFile menjamin nama unik (dua pick dalam satu
                // milidetik tidak saling menimpa).
                File out = File.createTempFile("pick_", safeExtension(name), dir);
                if (!copyTo(uri, out) || out.length() == 0) {
                    if (!out.delete()) out.deleteOnExit();
                    path = "";
                } else {
                    path = out.getAbsolutePath();
                }
            } catch (Throwable t) {
                path = "";
            }
        }
        deliver(resultCode, path, name, sUri);
        finish();
    }

    private void deliver(int resultCode, String path, String name, String uri) {
        try {
            onFilePicked(mode, resultCode, path == null ? "" : path,
                         name == null ? "" : name, uri == null ? "" : uri);
        } catch (Throwable ignored) {
            // Never let a Java-side failure crash the native process.
        }
    }

    private String displayName(Uri uri) {
        String name = "";
        if (ContentResolver.SCHEME_CONTENT.equals(uri.getScheme())) {
            Cursor c = null;
            try {
                c = getContentResolver().query(uri, null, null, null, null);
                if (c != null && c.moveToFirst()) {
                    int idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                    if (idx >= 0) name = c.getString(idx);
                }
            } catch (Throwable ignored) {
            } finally {
                if (c != null) c.close();
            }
        }
        if (name == null || name.isEmpty()) {
            String last = uri.getLastPathSegment();
            name = (last == null) ? "world.mcworld" : last;
        }
        return name;
    }

    private boolean copyTo(Uri uri, File out) throws IOException {
        InputStream in = getContentResolver().openInputStream(uri);
        if (in == null) return false;   // jangan buat file kosong lebih dulu
        try (OutputStream os = new FileOutputStream(out)) {
            byte[] buf = new byte[16384];
            int n;
            while ((n = in.read(buf)) > 0) os.write(buf, 0, n);
        } finally {
            in.close();
        }
        return true;
    }

    /** Keep the real extension (mcworld, mctemplate, dat …) but strip anything unsafe. */
    private static String safeExtension(String name) {
        int dot = name.lastIndexOf('.');
        if (dot < 0 || dot == name.length() - 1) return "";
        StringBuilder sb = new StringBuilder();
        String ext = name.substring(dot + 1).toLowerCase(Locale.ROOT);
        for (int i = 0; i < ext.length(); i++) {
            char ch = ext.charAt(i);
            if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) sb.append(ch);
            else break;
        }
        return sb.length() == 0 ? "" : "." + sb;
    }
}
