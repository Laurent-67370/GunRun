// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the first screen. The player picks their own sets once (neogeo.zip and each game's); the files
// the games read are unpacked into the app's own storage (RomImport), where the game reads them as the PC launcher's
// go.cpp has it read its folder (--rom-path). Then one button for each game.
package local.gunrun;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.WindowInsets;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.BufferedReader;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;

public class LauncherActivity extends Activity {
    private static final int PICK = 1;
    private final List<Games.Game> games =
        new ArrayList<>(); // (those whose library this APK has: assets/games.txt, tools/android_apk.py)
    private final List<Button> play = new ArrayList<>();
    private TextView status;
    private boolean busy;

    static File gamesFolder(Context c) {
        return new File(c.getFilesDir(), "games");
    }
    // The game GameActivity runs, by its id. A file and not the intent: Android may bring the activity back with an
    // older one.
    static File chosenFile(Context c) {
        return new File(gamesFolder(c), "chosen.txt");
    }

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        try (BufferedReader r =
                 new BufferedReader(new InputStreamReader(getAssets().open("games.txt"), StandardCharsets.UTF_8))) {
            for (String l; (l = r.readLine()) != null;) {
                Games.Game g = Games.byId(l.trim());
                if (g != null)
                    games.add(g);
            }
        } catch (IOException e) {
            android.util.Log.e("GunRun", "games.txt", e);
        }
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER_HORIZONTAL);
        box.setPadding(48, 48, 48, 48);
        TextView title = new TextView(this);
        title.setText("GunRun");
        title.setTextSize(28);
        title.setTextColor(Color.rgb(255, 196, 64));
        title.setGravity(Gravity.CENTER);
        box.addView(title);
        for (Games.Game g : games) {
            Button b = new Button(this);
            b.setOnClickListener(v -> start(g));
            play.add(b);
            box.addView(b);
        }
        status = new TextView(this);
        status.setTextSize(16);
        status.setTextColor(Color.WHITE);
        status.setPadding(0, 24, 0, 24);
        box.addView(status);
        Button pick = new Button(this);
        pick.setText(R.string.add_sets);
        pick.setOnClickListener(v -> {
            if (busy)
                return;
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
            startActivityForResult(i, PICK);
        });
        box.addView(pick);
        ScrollView scroll = new ScrollView(this);
        scroll.setBackgroundColor(Color.rgb(20, 18, 16));
        scroll.setFillViewport(true);
        scroll.addView(box);
        // (the app draws under Android's bars and the camera: what is to be read and touched stays beside them)
        scroll.setOnApplyWindowInsetsListener((v, all) -> {
            android.graphics.Insets i =
                all.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            v.setPadding(i.left, i.top, i.right, i.bottom);
            return WindowInsets.CONSUMED;
        });
        setContentView(scroll);
        refresh(null);
    }

    // How the last game ended, if it was with an error (Game3Activity)
    private static File noteFile(Context c) {
        return new File(gamesFolder(c), "ended.txt");
    }

    static void leaveNote(Context c, String note) {
        try {
            Files.write(noteFile(c).toPath(), note.getBytes(StandardCharsets.UTF_8));
        } catch (IOException e) {
            android.util.Log.e("GunRun", "ended.txt", e);
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        String ended = howItEnded();
        if (ended == null)
            return;
        new AlertDialog.Builder(this)
            .setTitle(R.string.stopped)
            .setMessage(ended)
            .setPositiveButton(android.R.string.ok, null)
            .setNeutralButton(R.string.copy_text,
                (dialog, which) -> getSystemService(ClipboardManager.class)
                    .setPrimaryClip(ClipData.newPlainText("GunRun", ended)))
            .show();
    }

    // The error or the crash that ended the last game, once, with the end of its log; else null
    private String howItEnded() {
        String how = null;
        try {
            if (noteFile(this).isFile())
                how = new String(Files.readAllBytes(noteFile(this).toPath()), StandardCharsets.UTF_8);
            noteFile(this).delete();
            SharedPreferences seen = getSharedPreferences("ended", MODE_PRIVATE);
            if (how == null && Build.VERSION.SDK_INT >= 30)
                for (ApplicationExitInfo one :
                    getSystemService(ActivityManager.class).getHistoricalProcessExitReasons(null, 0, 5)) {
                    int reason = one.getReason();
                    boolean crash = reason == ApplicationExitInfo.REASON_CRASH
                        || reason == ApplicationExitInfo.REASON_CRASH_NATIVE
                        || reason == ApplicationExitInfo.REASON_ANR;
                    if (!crash || one.getTimestamp() <= seen.getLong("time", 0))
                        continue;
                    seen.edit().putLong("time", one.getTimestamp()).apply();
                    how = one.toString();
                    break;
                }
            if (how == null)
                return null;
            String id = new String(Files.readAllBytes(chosenFile(this).toPath()), StandardCharsets.UTF_8).trim();
            File log = Game3Activity.log(new File(gamesFolder(this), id));
            if (log.isFile()) {
                String text = new String(Files.readAllBytes(log.toPath()), StandardCharsets.UTF_8);
                how += "\n\n" + text.substring(Math.max(0, text.length() - 1500));
            }
        } catch (IOException e) {
            android.util.Log.e("GunRun", "ended", e);
        }
        return how;
    }

    private void refresh(String note) {
        File dir = gamesFolder(this);
        StringBuilder text = new StringBuilder(note != null ? note + "\n\n" : "");
        List<String> bios = Games.missingBios(dir);
        if (!bios.isEmpty())
            text.append(getString(R.string.bios_missing, String.join(", ", bios))).append("\n\n");
        boolean any = false;
        for (int i = 0; i < games.size(); i++) {
            Games.Game g = games.get(i);
            List<String> m = Games.missing(dir, g);
            boolean ready = m.isEmpty() && (bios.isEmpty() || !Games.neoGeo(g));
            any |= ready;
            play.get(i).setText(ready ? getString(R.string.play, g.title)
                                      : getString(R.string.game_to_add, g.title, m.isEmpty() ? "neogeo" : g.id));
            play.get(i).setEnabled(ready && !busy);
            List<String> hurt = Games.damaged(dir, g);
            if (!hurt.isEmpty())
                text.append(getString(R.string.damaged, g.title, String.join(", ", hurt), g.id)).append("\n\n");
            // (all of them missing: the set was not added yet, which the button says; some: a set of another version)
            if (!m.isEmpty() && 2 * m.size() < g.files.length)
                text.append(getString(R.string.missing, g.title, String.join(", ", m))).append("\n\n");
        }
        text.append(getString(any ? R.string.controls : R.string.add_help));
        status.setText(text);
    }

    // The game runs in a process of its own (AndroidManifest.xml): it is started once in it and never again. One still
    // closing gets two seconds to write its saves.
    private void start(Games.Game g) {
        if (busy)
            return;
        busy = true;
        refresh(null);
        new Thread(() -> {
            String error = null;
            try {
                for (int i = 0; i < 20 && gameProcess() != 0; i++)
                    Thread.sleep(100);
                int pid = gameProcess();
                if (pid != 0) {
                    android.os.Process.killProcess(pid);
                    Thread.sleep(200);
                }
                Files.write(chosenFile(this).toPath(), g.id.getBytes(StandardCharsets.UTF_8));
            } catch (Exception e) {
                error = getString(R.string.no_start, e);
            }
            final String note = error;
            runOnUiThread(() -> {
                busy = false;
                refresh(note);
                if (note == null)
                    startActivity(new Intent(this, screen(g)));
            });
        }).start();
    }

    private static Class<?> screen(Games.Game g) {
        if (!Games.neoGeo(g))
            return Game6Activity.class;
        return Games.newEngine(g) ? Game3Activity.class : GameActivity.class;
    }

    private int gameProcess() {
        List<ActivityManager.RunningAppProcessInfo> all =
            getSystemService(ActivityManager.class).getRunningAppProcesses();
        if (all != null)
            for (ActivityManager.RunningAppProcessInfo p : all)
                if (p.processName.startsWith(getPackageName() + ":game"))
                    return p.pid;
        return 0;
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK || result != RESULT_OK || data == null)
            return;
        List<Uri> uris = new ArrayList<>();
        if (data.getClipData() != null)
            for (int i = 0; i < data.getClipData().getItemCount(); i++)
                uris.add(data.getClipData().getItemAt(i).getUri());
        else if (data.getData() != null)
            uris.add(data.getData());
        busy = true;
        refresh(getString(R.string.copying));
        new Thread(() -> {
            RomImport r = new RomImport();
            String note;
            try {
                for (Uri u : uris)
                    try (InputStream in = getContentResolver().openInputStream(u)) {
                        r.zip(in, gamesFolder(this));
                    }
                note = r.kept > 0 ? getString(R.string.copied, r.kept)
                                  : getString(r.unknown > 0       ? R.string.none_known
                                            : r.damaged.isEmpty() ? R.string.not_zip
                                                                  : R.string.none_good);
                if (!r.damaged.isEmpty())
                    note += "\n" + getString(R.string.damaged_in_zip, String.join(", ", r.damaged));
            } catch (Exception e) {
                note = getString(R.string.copy_failed, e);
            }
            final String shown = note;
            runOnUiThread(() -> {
                busy = false;
                refresh(shown);
            });
        }).start();
    }
}
