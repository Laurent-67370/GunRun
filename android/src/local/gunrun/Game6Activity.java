// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: Metal Slug 6, on the core of ms6 with the small player of ms6/android. It uses SDL 3, as
// Game3Activity does. The core reads mslug6.zip: it is made here, once, from the player's files.
package local.gunrun;

import android.os.Bundle;
import android.os.Process;
import android.util.Log;
import android.widget.Toast;

import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

import org.libsdl3.app.SDLActivity;

public class Game6Activity extends SDLActivity {
    private File home;

    @Override
    protected void onCreate(Bundle saved) {
        home = Games.home(LauncherActivity.gamesFolder(this), GameScreen.chosen(this));
        GameScreen.variable("RECOMP_LOG", Game3Activity.log(home).getPath());
        super.onCreate(saved);
        GameScreen.addControls(this, mLayout, (code, down) -> {
            if (down)
                SDLActivity.onNativeKeyDown(code);
            else
                SDLActivity.onNativeKeyUp(code);
        });
        GameScreen.hideBars(this);
        if (!new File(save(), "ms6_boot.state").exists())
            Toast.makeText(this, R.string.first_start, Toast.LENGTH_LONG).show();
    }

    private File save() {
        return new File(home, "saves");
    }

    private File zip() {
        return new File(home, "mslug6.zip");
    }

    // Not compressed: the files hardly get smaller
    static void pack(File from, String[] files, File zip) throws IOException {
        File part = new File(zip.getPath() + ".part");
        try (ZipOutputStream out = new ZipOutputStream(new BufferedOutputStream(new FileOutputStream(part), 1 << 16))) {
            out.setMethod(ZipOutputStream.STORED);
            for (int i = 0; i < files.length; i += 2) {
                File file = new File(from, files[i]);
                ZipEntry entry = new ZipEntry(files[i]);
                entry.setSize(file.length());
                entry.setCompressedSize(file.length());
                entry.setCrc(Long.parseLong(files[i + 1], 16));
                out.putNextEntry(entry);
                Files.copy(file.toPath(), out);
                out.closeEntry();
            }
        }
        if (!part.renameTo(zip))
            throw new IOException("cannot write " + zip);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        // Not System.exit: it would take the core apart while its threads may still run
        Process.killProcess(Process.myPid());
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus)
            GameScreen.hideBars(this);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL3", "mslug6"};
    }

    @Override
    protected String[] getArguments() {
        return new String[] {"--roms", home.getPath(), "--save", save().getPath()};
    }

    // On SDL's own thread, so the screen goes on while the zip is written
    @Override
    protected void main() {
        save().mkdirs();
        try {
            if (!zip().exists()) {
                Games.Game game = Games.byId("mslug6");
                pack(Games.roms(LauncherActivity.gamesFolder(this), game), game.files, zip());
            }
        } catch (IOException e) {
            Log.e("GunRun", "mslug6.zip", e);
            LauncherActivity.leaveNote(this, "mslug6.zip: " + e);
            return;
        }
        int code = SDLActivity.nativeRunMain(getMainSharedObject(), getMainFunction(), getArguments());
        if (code != 0)
            LauncherActivity.leaveNote(this, "main: " + code);
    }
}
