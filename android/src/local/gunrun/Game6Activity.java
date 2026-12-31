// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: Metal Slug 6, on the core of ms6 with the PC's own player and menu. It uses SDL 3, as
// Game3Activity does. The core reads mslug6.zip: it is made here, once, from the player's files. The pause button and
// Android's Back open the game's menu.
package local.gunrun;

import android.app.AlertDialog;
import android.os.Bundle;
import android.os.Process;
import android.util.Log;
import android.view.KeyEvent;
import android.widget.Toast;

import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.text.DateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

import org.libsdl3.app.SDLActivity;

public class Game6Activity extends SDLActivity {
    private static final int LOAD = 10; // What ask() takes: the game as it was left (phone6.cpp)
    private File home;
    private GameMenu menu;

    private static native void ask(int what);

    @Override
    protected void onCreate(Bundle saved) {
        home = Games.home(LauncherActivity.gamesFolder(this), GameScreen.chosen(this));
        GameScreen.variable("RECOMP_LOG", Game3Activity.log(home).getPath());
        GameScreen.useLanguage();
        super.onCreate(saved);
        menu = GameScreen.addControls(this, mLayout, (code, down) -> {
            if (down)
                SDLActivity.onNativeKeyDown(code);
            else
                SDLActivity.onNativeKeyUp(code);
        });
        GameScreen.hideBars(this);
        if (!new File(save(), "ms6_boot.state").exists())
            Toast.makeText(this, R.string.first_start, Toast.LENGTH_LONG).show();
        else if (!again() && place().exists())
            new AlertDialog.Builder(this)
                .setTitle(R.string.go_on)
                .setMessage(when(place()))
                .setPositiveButton(R.string.go_on_yes, (dialog, which) -> ask(LOAD))
                .setNegativeButton(R.string.go_on_no, null)
                .show();
    }

    // Started again by the game itself (screen shape, play area): it goes on where it was, without a question
    private boolean again() {
        return getIntent().getBooleanExtra(GameScreen.LOAD, false);
    }

    // The place kept when the app was left. The game has one for each play area, as the settings say
    private File place() {
        int shape = 0, area = 0;
        try {
            for (String line : Files.readAllLines(new File(save(), "settings.ini").toPath())) {
                String[] parts = line.split("=", 2);
                if (parts.length == 2 && parts[1].trim().matches("\\d+")) {
                    if (parts[0].trim().equals("shape"))
                        shape = Integer.parseInt(parts[1].trim());
                    else if (parts[0].trim().equals("area"))
                        area = Integer.parseInt(parts[1].trim());
                }
            }
        } catch (IOException e) { // Not there before the first start
            shape = area = 0;
        }
        return new File(save(), "states-" + (shape == 2 ? "4x3" : area == 1 ? "original" : "full") + "/slot0.state");
    }

    private static String when(File file) {
        return DateFormat.getDateTimeInstance(DateFormat.SHORT, DateFormat.SHORT).format(new Date(file.lastModified()));
    }

    @Override
    protected boolean onUnhandledMessage(int command, Object value) {
        return menu != null && menu.told(command, value);
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        return menu != null && menu.back(event) || super.dispatchKeyEvent(event);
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
        String[] usual = {"--roms", home.getPath(), "--save", save().getPath()};
        if (!again())
            return usual;
        String[] all = Arrays.copyOf(usual, usual.length + 2);
        all[usual.length] = "--load";
        all[usual.length + 1] = "0";
        return all;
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
        if (code != 0 && !Setup.startsAgain(code))
            LauncherActivity.leaveNote(this, "main: " + code);
        try {
            Setup.leaveAgain(home, "mslug6", code, new Setup(home, "mslug6").language());
        } catch (IOException e) {
            Log.e("GunRun", "again", e);
        }
    }
}
