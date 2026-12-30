// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the first screen. The player picks their own sets once (neogeo.zip and each game's); the files the games read are
// unpacked into the app's own storage (RomImport), where the game reads them as the PC launcher's go.cpp has it read its folder (--rom-path).
// Then one button for each game.
package local.gunrun;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Context;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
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
    private final List<Games.Game> games = new ArrayList<>(); // (those whose library this APK has: assets/games.txt, tools/android_apk.py)
    private final List<Button> play = new ArrayList<>();
    private TextView status;
    private boolean busy;

    static File gamesFolder(Context c) { return new File(c.getFilesDir(), "games"); }
    // The game GameActivity runs, by its id. A file and not the intent: Android may bring the activity back with an older one.
    static File chosenFile(Context c) { return new File(gamesFolder(c), "chosen.txt"); }

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        Games.moveOldBios(gamesFolder(this));
        try (BufferedReader r = new BufferedReader(new InputStreamReader(getAssets().open("games.txt"), StandardCharsets.UTF_8))) {
            for (String l; (l = r.readLine()) != null;) {
                Games.Game g = Games.byId(l.trim());
                if (g != null) games.add(g);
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
        pick.setText("Ajouter mes fichiers .zip");
        pick.setOnClickListener(v -> {
            if (busy) return;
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
        setContentView(scroll);
        refresh(null);
    }

    private void refresh(String note) {
        File dir = gamesFolder(this);
        StringBuilder text = new StringBuilder(note != null ? note + "\n\n" : "");
        List<String> bios = Games.missingBios(dir);
        if (!bios.isEmpty()) text.append("neogeo.zip, nécessaire à tous les jeux, manque : ").append(String.join(", ", bios)).append("\n\n");
        boolean any = false;
        for (int i = 0; i < games.size(); i++) {
            Games.Game g = games.get(i);
            List<String> m = Games.missing(dir, g);
            boolean ready = m.isEmpty() && bios.isEmpty();
            any |= ready;
            play.get(i).setText(ready ? "Jouer à " + g.title : g.title + " (" + g.id + ".zip à ajouter)");
            if (m.isEmpty() && !ready) play.get(i).setText(g.title + " (neogeo.zip à ajouter)");
            play.get(i).setEnabled(ready && !busy);
            List<String> hurt = Games.damaged(dir, g);
            if (!hurt.isEmpty())
                text.append(g.title).append(" : ").append(String.join(", ", hurt))
                    .append(" est abîmé. Le jeu démarre, mais des images ou des sons peuvent être faux. Ajoute une copie saine de ").append(g.id).append(".zip pour corriger.\n\n");
            // (all of them missing: the set was not added yet, which the button says; some: a set of another version)
            if (!m.isEmpty() && 2 * m.size() < g.files.length)
                text.append(g.title).append(", fichiers manquants ou d'une autre version : ").append(String.join(", ", m)).append("\n\n");
        }
        if (any) text.append("Commandes : stick à gauche ; A tir, B saut, C grenade ; COIN puis START pour commencer. La roue ⚙ en haut à gauche du jeu règle les boutons.");
        else text.append("Ajoute tes propres fichiers (les jeux MAME ou FinalBurn Neo). Tu peux en choisir plusieurs à la fois. Ils sont copiés dans l'application, une seule fois.");
        status.setText(text);
    }

    // The game runs in a process of its own (AndroidManifest.xml): it is started once in it and never again. One still closing gets two
    // seconds to write its saves.
    private void start(Games.Game g) {
        if (busy) return;
        busy = true;
        refresh(null);
        new Thread(() -> {
            String error = null;
            try {
                for (int i = 0; i < 20 && gameProcess() != 0; i++) Thread.sleep(100);
                int pid = gameProcess();
                if (pid != 0) { android.os.Process.killProcess(pid); Thread.sleep(200); }
                Files.write(chosenFile(this).toPath(), g.id.getBytes(StandardCharsets.UTF_8));
            } catch (Exception e) {
                error = "Le jeu n'a pas pu démarrer : " + e;
            }
            final String note = error;
            runOnUiThread(() -> {
                busy = false;
                refresh(note);
                if (note == null) startActivity(new Intent(this, GameActivity.class));
            });
        }).start();
    }

    private int gameProcess() {
        List<ActivityManager.RunningAppProcessInfo> all = getSystemService(ActivityManager.class).getRunningAppProcesses();
        if (all != null)
            for (ActivityManager.RunningAppProcessInfo p : all) if (p.processName.equals(getPackageName() + ":game")) return p.pid;
        return 0;
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK || result != RESULT_OK || data == null) return;
        List<Uri> uris = new ArrayList<>();
        if (data.getClipData() != null)
            for (int i = 0; i < data.getClipData().getItemCount(); i++) uris.add(data.getClipData().getItemAt(i).getUri());
        else if (data.getData() != null) uris.add(data.getData());
        busy = true;
        refresh("Copie en cours…");
        new Thread(() -> {
            RomImport r = new RomImport();
            String note;
            try {
                for (Uri u : uris)
                    try (InputStream in = getContentResolver().openInputStream(u)) { r.zip(in, gamesFolder(this)); }
                note = r.kept > 0 ? r.kept + " fichiers reconnus et copiés."
                    : r.unknown > 0 ? "Aucun fichier reconnu : ces jeux sont d'une autre version que celle que GunRun connaît."
                    : r.damaged.isEmpty() ? "Ce ne sont pas des fichiers .zip." : "Aucun fichier sain à copier.";
                if (!r.damaged.isEmpty())
                    note += "\nAbîmés dans le zip : " + String.join(", ", r.damaged) + ".";
            } catch (Exception e) {
                note = "La copie a échoué : " + e;
            }
            final String shown = note;
            runOnUiThread(() -> { busy = false; refresh(shown); });
        }).start();
    }
}
