package org.lucerna.app;

import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;

// Runs the Lucerna program (libmain.so, SDL linked into it): on the game the
// app carries, as `lucerna game.lucerna` would, or with none, when the
// engine shows the games it has. A .lucerna file opened with the app is
// copied among those games first, and is the game run.
public class LucernaActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] {"main"};
    }

    @Override
    protected String[] getArguments() {
        List<String> arguments = new ArrayList<>();
        if (!BuildConfig.GAME.isEmpty()) {
            arguments.add(BuildConfig.GAME);
        } else {
            File opened = taken(getIntent());
            if (opened != null) arguments.add(opened.getPath());
        }
        arguments.addAll(monkey(getIntent()));
        return arguments.toArray(new String[0]);
    }

    // A test on a phone or an emulator: the game played by chance (see
    // docs/proofs.md), started with
    // `adb shell am start -n PACKAGE/org.lucerna.app.LucernaActivity --el monkey SEED --ei frames N`.
    // Only numbers are taken, so an intent can ask for nothing else.
    private List<String> monkey(Intent intent) {
        List<String> arguments = new ArrayList<>();
        if (intent == null || !intent.hasExtra("monkey")) return arguments;
        arguments.add("--monkey");
        arguments.add(Long.toString(intent.getLongExtra("monkey", 1)));
        if (intent.hasExtra("frames")) {
            arguments.add("--frames");
            arguments.add(Integer.toString(intent.getIntExtra("frames", 6000)));
        }
        return arguments;
    }

    // A file opened while the app runs joins the games shown.
    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        if (BuildConfig.GAME.isEmpty()) taken(intent);
    }

    // The package an intent brings, copied into the engine's folder of
    // games (files/games, where the engine looks); null if it brings none
    // or it cannot be read.
    private File taken(Intent intent) {
        if (intent == null || !Intent.ACTION_VIEW.equals(intent.getAction())) return null;
        Uri uri = intent.getData();
        if (uri == null) return null;
        File folder = new File(getFilesDir(), "games");
        if (!folder.isDirectory() && !folder.mkdirs()) return null;
        File file = new File(folder, nameOf(uri));
        File partial = new File(folder, file.getName() + ".part");
        try (InputStream in = getContentResolver().openInputStream(uri);
                OutputStream out = new FileOutputStream(partial)) {
            if (in == null) return null;
            byte[] buffer = new byte[65536];
            for (int count; (count = in.read(buffer)) > 0; ) out.write(buffer, 0, count);
        } catch (Exception failed) {
            partial.delete();
            return null;
        }
        file.delete();
        return partial.renameTo(file) ? file : null;
    }

    // What the file of an address is called, as a name safe to keep it
    // under, ending in .lucerna.
    private String nameOf(Uri uri) {
        String name = null;
        try (Cursor cursor = getContentResolver().query(uri, new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (cursor != null && cursor.moveToFirst()) name = cursor.getString(0);
        } catch (Exception failed) {
            name = null;
        }
        if (name == null) name = uri.getLastPathSegment();
        if (name == null) name = "game";
        name = name.substring(name.lastIndexOf('/') + 1);
        if (name.endsWith(".lucerna")) name = name.substring(0, name.length() - ".lucerna".length());
        name = name.replaceAll("[^A-Za-z0-9_-]", "_");
        if (name.isEmpty()) name = "game";
        return name + ".lucerna";
    }
}
