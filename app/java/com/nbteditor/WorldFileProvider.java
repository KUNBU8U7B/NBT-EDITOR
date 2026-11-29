package com.nbteditor;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;

import java.io.File;
import java.io.FileNotFoundException;

/**
 * FileProvider minimal untuk menyerahkan file .mcworld sementara ke Minecraft.
 *
 * File disimpan di getExternalFilesDir(null)/export.mcworld — app-specific
 * external storage seperti referensi — TIDAK di folder Download dan TIDAK
 * terlihat sebagai file ekspor permanen. Provider ini memberi akses lewat
 * content:// Uri dengan izin sementara (FLAG_GRANT_READ_URI_PERMISSION)
 * saat "Open in Minecraft" dipilih.
 *
 * Menggunakan API Android standar saja (tanpa androidx) agar tetap bisa
 * dikompilasi dengan android.jar + javac/d8 dari skrip build yang ada.
 */
public class WorldFileProvider extends ContentProvider {

    public static final String AUTHORITY = "com.nbteditor.fileprovider";
    public static final String PATH = "mcworld";
    public static final String MIME = "application/x-mcworld";

    /** Nama tetap, sama seperti referensi (export.mcworld). */
    public static final String EXPORT_NAME = "export.mcworld";

    /** Satu-satunya pembuat Uri; dipakai oleh jembatan Minecraft.
     *  Last path segment harus berakhir .mcworld agar intent-filter MCPE cocok. */
    public static Uri uriFor(Context ctx, File file) {
        return Uri.parse("content://" + AUTHORITY + "/" + Uri.encode(file.getName()));
    }

    @Override
    public boolean onCreate() {
        return true;
    }

    private File fileFor(Uri uri) throws FileNotFoundException {
        String name = uri.getLastPathSegment();
        if (name == null || name.isEmpty() || name.contains("/") || name.contains(".."))
            throw new FileNotFoundException("Invalid mcworld name");
        Context ctx = getContext();
        if (ctx == null) throw new FileNotFoundException("No context");
        File dir = ctx.getExternalFilesDir(null);
        if (dir == null) throw new FileNotFoundException("No external files dir");
        return new File(dir, name);
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        File f = fileFor(uri);
        if (!f.isFile()) throw new FileNotFoundException(f.getAbsolutePath());
        // FileProvider mendukung mode "r"/"rw"/"w"; hand-off hanya butuh baca.
        int flags = ParcelFileDescriptor.MODE_READ_ONLY;
        if (mode != null && !mode.startsWith("r")) {
            flags = ParcelFileDescriptor.MODE_READ_WRITE;
            if (mode.startsWith("w")) flags |= ParcelFileDescriptor.MODE_CREATE |
                                               ParcelFileDescriptor.MODE_TRUNCATE;
        }
        return ParcelFileDescriptor.open(f, flags);
    }

    @Override
    public String getType(Uri uri) {
        return MIME;
    }

    /** Minecraft / file manager biasanya menanyakan nama dan ukuran file. */
    @Override
    public Cursor query(Uri uri, String[] projection, String selection,
                        String[] selectionArgs, String sortOrder) {
        try {
            File f = fileFor(uri);
            MatrixCursor c = new MatrixCursor(new String[]{"_display_name", "_size"});
            c.addRow(new Object[]{f.getName(), f.length()});
            return c;
        } catch (Throwable t) {
            // Returning null from query() made some consumers treat the Uri as
            // broken. An empty cursor is a safe answer for an unknown file.
            return new MatrixCursor(new String[]{"_display_name", "_size"});
        }
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) { return null; }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) { return 0; }

    @Override
    public int update(Uri uri, ContentValues values, String selection, String[] selectionArgs) {
        return 0;
    }
}
