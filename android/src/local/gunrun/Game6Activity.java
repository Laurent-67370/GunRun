// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: Metal Slug 6, on the core of ms6 with the small player of ms6/android. It uses SDL 3, as
// Game3Activity does. The core reads mslug6.zip: it is made here, once, from the player's files. The pause button and
// Android's Back open the game's menu (ms6/android/ms6menu.cpp).
package local.gunrun;

import android.app.AlertDialog;
import android.content.pm.PackageManager;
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
import java.util.Date;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

import org.libsdl3.app.SDLActivity;

public class Game6Activity extends SDLActivity {
    private static final int LOAD = 10; // What ask() takes: the game as it was left (ms6android.cpp)
    // The settings of the app's own menu before 0.24, which the game's menu begins with: the sum of 1 << row,
    // 1 to 8, 1 to 9
    private static final int TRAINING = 100, DIFFICULTY = 200, LIVES = 300;
    private static final int USUAL_DIFFICULTY = 4, USUAL_LIVES = 3; // The arcade's own
    private File home;
    private GameMenu menu;

    private static native void ask(int what);

    @Override
    protected void onCreate(Bundle saved) {
        home = Games.home(LauncherActivity.gamesFolder(this), GameScreen.chosen(this));
        GameScreen.variable("RECOMP_LOG", Game3Activity.log(home).getPath());
        GameScreen.useLanguage();
        GameScreen.variable("MS6_TRAINING", String.valueOf(TRAINING + training()));
        GameScreen.variable("MS6_DIFFICULTY", String.valueOf(DIFFICULTY + difficulty()));
        GameScreen.variable("MS6_LIVES", String.valueOf(LIVES + lives()));
        GameScreen.variable("MS6_60", smooth() ? "1" : "0");
        GameScreen.variable("MS6_TOO_MUCH", getString(R.string.too_much));
        GameScreen.variable("MS6_LOADED", getString(R.string.loaded));
        GameScreen.variable("MS6_NOT_LOADED", getString(R.string.not_loaded));
        String build = "title-" + version() + ".state"; // An older version's could not suit this one
        GameScreen.variable("MS6_BUILD", String.valueOf(version()));
        File[] old = save().listFiles((folder, name) -> name.startsWith("title-") && !name.equals(build));
        for (File file : old != null ? old : new File[0])
            file.delete();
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
        else if (slot(0).exists())
            new AlertDialog.Builder(this)
                .setTitle(R.string.go_on)
                .setMessage(when(slot(0)))
                .setPositiveButton(R.string.go_on_yes, (dialog, which) -> ask(LOAD))
                .setNegativeButton(R.string.go_on_no, null)
                .show();
    }

    private long version() {
        try {
            return getPackageManager().getPackageInfo(getPackageName(), 0).getLongVersionCode();
        } catch (PackageManager.NameNotFoundException e) {
            return 0;
        }
    }

    private File slot(int number) {
        return new File(save(), "slot" + number + ".state");
    }

    private static String when(File file) {
        return DateFormat.getDateTimeInstance(DateFormat.SHORT, DateFormat.SHORT).format(new Date(file.lastModified()));
    }

    private int training() {
        return getPreferences(MODE_PRIVATE).getInt("training", 0);
    }

    private int difficulty() {
        return getPreferences(MODE_PRIVATE).getInt("difficulty", USUAL_DIFFICULTY);
    }

    private int lives() {
        return getPreferences(MODE_PRIVATE).getInt("lives", USUAL_LIVES);
    }

    private boolean smooth() {
        return getPreferences(MODE_PRIVATE).getBoolean("smooth", true);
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
