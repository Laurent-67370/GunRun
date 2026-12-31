// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: Metal Slug 6, on the core of ms6 with the small player of ms6/android. It uses SDL 3, as
// Game3Activity does. The core reads mslug6.zip: it is made here, once, from the player's files. The pause button and
// Android's Back open a menu with the saves. While it is there the game has no focus and stands still.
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
    // What ask() takes (ms6android.cpp): a slot to save to, LOAD + a slot (0: the game as it was left), SMOOTH
    // + 1 or 0: 60 fps on or off, QUIT, or a setting:
    // TRAINING + the sum of 1 << row, DIFFICULTY + 1 to 8, LIVES + 1 to 9
    private static final int SLOTS = 3, LOAD = 10, SMOOTH = 20, QUIT = 99;
    private static final int TRAINING = 100, DIFFICULTY = 200, LIVES = 300;
    private static final int USUAL_DIFFICULTY = 4, USUAL_LIVES = 3; // The arcade's own
    private File home;
    private AlertDialog menu;

    private static native void ask(int what);

    @Override
    protected void onCreate(Bundle saved) {
        home = Games.home(LauncherActivity.gamesFolder(this), GameScreen.chosen(this));
        GameScreen.variable("RECOMP_LOG", Game3Activity.log(home).getPath());
        GameScreen.variable("MS6_TRAINING", String.valueOf(TRAINING + training()));
        GameScreen.variable("MS6_DIFFICULTY", String.valueOf(DIFFICULTY + difficulty()));
        GameScreen.variable("MS6_LIVES", String.valueOf(LIVES + lives()));
        GameScreen.variable("MS6_60", smooth() ? "1" : "0");
        GameScreen.variable("MS6_TOO_MUCH", getString(R.string.too_much));
        GameScreen.variable("MS6_SAVED", getString(R.string.saved));
        GameScreen.variable("MS6_LOADED", getString(R.string.loaded));
        GameScreen.variable("MS6_NOT_SAVED", getString(R.string.not_saved));
        GameScreen.variable("MS6_NOT_LOADED", getString(R.string.not_loaded));
        String build = "title-" + version() + ".state"; // An older version's could not suit this one
        GameScreen.variable("MS6_BUILD", String.valueOf(version()));
        File[] old = save().listFiles((folder, name) -> name.startsWith("title-") && !name.equals(build));
        for (File file : old != null ? old : new File[0])
            file.delete();
        super.onCreate(saved);
        GameScreen.addControls(this, mLayout, (code, down) -> {
            if (code == KeyEvent.KEYCODE_F1) {
                if (down)
                    showMenu();
            } else if (down)
                SDLActivity.onNativeKeyDown(code);
            else
                SDLActivity.onNativeKeyUp(code);
        });
        GameScreen.hideBars(this);
        if (!new File(save(), "ms6_boot.state").exists())
            Toast.makeText(this, R.string.first_start, Toast.LENGTH_LONG).show();
        else if (slot(0).exists())
            show(new AlertDialog.Builder(this)
                     .setTitle(R.string.go_on)
                     .setMessage(when(slot(0)))
                     .setPositiveButton(R.string.go_on_yes, (dialog, which) -> ask(LOAD))
                     .setNegativeButton(R.string.go_on_no, null));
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

    private void show(AlertDialog.Builder builder) {
        if (menu != null && menu.isShowing() || isFinishing())
            return;
        menu = builder.show();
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

    private void set(String name, int value, int asks) {
        getPreferences(MODE_PRIVATE).edit().putInt(name, value).apply();
        ask(asks + value);
    }

    private void showRules() {
        String[] rows = {getString(R.string.difficulty, difficulty()), getString(R.string.lives, lives())};
        show(new AlertDialog.Builder(this).setTitle(R.string.next_game).setItems(rows, (dialog, which) -> {
            menu = null;
            if (which == 0)
                showNumbers(R.string.difficulty_title, 8, USUAL_DIFFICULTY, difficulty(), "difficulty", DIFFICULTY);
            else
                showNumbers(R.string.lives_title, 9, USUAL_LIVES, lives(), "lives", LIVES);
        }));
    }

    private void showNumbers(int title, int last, int usual, int now, String name, int asks) {
        String[] rows = new String[last];
        for (int i = 0; i < last; i++)
            rows[i] = i + 1 == usual ? getString(R.string.usual, i + 1) : String.valueOf(i + 1);
        show(new AlertDialog.Builder(this).setTitle(title).setSingleChoiceItems(rows, now - 1, (dialog, which) -> {
            set(name, which + 1, asks);
            dialog.dismiss();
            menu = null;
            showRules();
        }));
    }

    private void showTraining() {
        String[] rows = getResources().getStringArray(R.array.training);
        boolean[] on = new boolean[rows.length];
        for (int i = 0; i < rows.length; i++)
            on[i] = (training() >> i & 1) != 0;
        show(new AlertDialog.Builder(this)
                 .setTitle(R.string.training_title)
                 .setMultiChoiceItems(rows, on, (dialog, which, checked) ->
                     set("training", checked ? training() | 1 << which : training() & ~(1 << which), TRAINING))
                 .setPositiveButton(R.string.resume, null));
    }

    private boolean smooth() {
        return getPreferences(MODE_PRIVATE).getBoolean("smooth", true);
    }

    private void showMenu() {
        String[] rows = {getString(R.string.resume), getString(R.string.save), getString(R.string.load),
            getString(R.string.rules, difficulty(), lives()),
            getString(training() != 0 ? R.string.training_on : R.string.training_off),
            getString(smooth() ? R.string.smooth_on : R.string.smooth_off), getString(R.string.quit)};
        show(new AlertDialog.Builder(this).setTitle(R.string.pause).setItems(rows, (dialog, which) -> {
            menu = null;
            if (which == 1 || which == 2)
                showSlots(which == 2);
            else if (which == 3)
                showRules();
            else if (which == 4)
                showTraining();
            else if (which == 5) {
                boolean on = !smooth();
                getPreferences(MODE_PRIVATE).edit().putBoolean("smooth", on).apply();
                ask(on ? SMOOTH + 1 : SMOOTH);
            } else if (which == 6)
                ask(QUIT);
        }));
    }

    private void showSlots(boolean load) {
        String[] rows = new String[SLOTS];
        for (int i = 0; i < SLOTS; i++) {
            File file = slot(i + 1);
            rows[i] = (i + 1) + "  ·  " + (file.exists() ? when(file) : getString(R.string.empty));
        }
        show(new AlertDialog.Builder(this)
                 .setTitle(load ? R.string.load : R.string.save)
                 .setItems(rows, (dialog, which) -> {
                     if (!load)
                         ask(which + 1);
                     else if (slot(which + 1).exists())
                         ask(LOAD + which + 1);
                 }));
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (event.getKeyCode() != KeyEvent.KEYCODE_BACK)
            return super.dispatchKeyEvent(event);
        if (event.getAction() == KeyEvent.ACTION_UP && !event.isCanceled())
            showMenu();
        return true;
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
