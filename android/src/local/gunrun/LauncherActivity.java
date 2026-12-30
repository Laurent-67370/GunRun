// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the first screen. The player picks their own mslug.zip and neogeo.zip once; their files are unpacked into the app's
// own storage (files/games/mslug/files), where the game reads them as the PC launcher's go.cpp has it read its folder (--rom-path).
package local.gunrun;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

public class LauncherActivity extends Activity {
    private static final int PICK = 1;
    // What Metal Slug 1 reads from the player's sets (games12/ms1/ms1game.c, games12/ng.c)
    static final String[] NEEDED = {"201-p1.p1", "201-c1.c1", "201-c2.c2", "201-c3.c3", "201-c4.c4", "201-s1.s1", "201-m1.m1",
            "201-v1.v1", "201-v2.v2", "sp-s2.sp1", "sfix.sfix", "sm1.sm1", "000-lo.lo"};
    private TextView status;
    private Button play;

    static File gameFolder(Activity a) { return new File(a.getFilesDir(), "games/mslug"); }
    static File romFolder(Activity a) { return new File(gameFolder(a), "files"); }

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER_HORIZONTAL);
        box.setPadding(48, 48, 48, 48);
        box.setBackgroundColor(Color.rgb(20, 18, 16));
        TextView title = new TextView(this);
        title.setText("GunRun · Metal Slug");
        title.setTextSize(28);
        title.setTextColor(Color.rgb(255, 196, 64));
        title.setGravity(Gravity.CENTER);
        box.addView(title);
        status = new TextView(this);
        status.setTextSize(16);
        status.setTextColor(Color.WHITE);
        status.setPadding(0, 24, 0, 24);
        box.addView(status);
        Button pick = new Button(this);
        pick.setText("Choisir mes fichiers mslug.zip et neogeo.zip");
        pick.setOnClickListener(v -> {
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
            startActivityForResult(i, PICK);
        });
        box.addView(pick);
        play = new Button(this);
        play.setText("Jouer");
        play.setOnClickListener(v -> startActivity(new Intent(this, GameActivity.class)));
        box.addView(play);
        ScrollView scroll = new ScrollView(this);
        scroll.addView(box);
        setContentView(scroll);
        refresh(null);
    }

    private List<String> missing() {
        List<String> out = new ArrayList<>();
        File dir = romFolder(this);
        for (String n : NEEDED)
            if (!new File(dir, n).isFile()) out.add(n);
        return out;
    }

    private void refresh(String note) {
        List<String> m = missing();
        String text = (note != null ? note + "\n\n" : "");
        if (m.isEmpty()) text += "Tes fichiers sont en place. Touche « Jouer ».\n\nCommandes : stick à gauche ; A tir, B saut, C grenade ; COIN puis START pour commencer. La roue ⚙ en haut à gauche règle les boutons (place, taille, opacité, vibration).";
        else text += "Choisis ton propre mslug.zip et ton neogeo.zip (les jeux MAME / FinalBurn Neo). Ils sont copiés dans l'application, une seule fois.\n\nManquants : " + String.join(", ", m);
        status.setText(text);
        play.setEnabled(m.isEmpty());
        play.setVisibility(m.isEmpty() ? View.VISIBLE : View.GONE);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK || result != RESULT_OK || data == null) return;
        List<Uri> uris = new ArrayList<>();
        if (data.getClipData() != null)
            for (int i = 0; i < data.getClipData().getItemCount(); i++) uris.add(data.getClipData().getItemAt(i).getUri());
        else if (data.getData() != null) uris.add(data.getData());
        status.setText("Copie en cours…");
        new Thread(() -> {
            String note;
            try {
                int n = 0;
                for (Uri u : uris) n += unpack(u);
                note = n + " fichiers copiés.";
            } catch (Exception e) {
                note = "La copie a échoué : " + e;
            }
            final String shown = note;
            runOnUiThread(() -> refresh(shown));
        }).start();
    }

    // The members of one zip, by their names in lower case and without folders, into the game's folder
    private int unpack(Uri uri) throws Exception {
        File dir = romFolder(this);
        dir.mkdirs();
        int n = 0;
        try (InputStream in = getContentResolver().openInputStream(uri); ZipInputStream zip = new ZipInputStream(in)) {
            byte[] buf = new byte[1 << 16];
            for (ZipEntry e; (e = zip.getNextEntry()) != null;) {
                if (e.isDirectory()) continue;
                String name = e.getName();
                name = name.substring(name.lastIndexOf('/') + 1).toLowerCase(Locale.ROOT);
                if (name.isEmpty() || name.startsWith(".")) continue;
                name = RomNames.gunRun(name);
                File out = new File(dir, name), part = new File(dir, name + ".part");
                try (OutputStream o = new FileOutputStream(part)) {
                    for (int k; (k = zip.read(buf)) > 0;) o.write(buf, 0, k);
                }
                if (!part.renameTo(out)) throw new Exception("cannot write " + name);
                n++;
            }
        }
        return n;
    }
}
