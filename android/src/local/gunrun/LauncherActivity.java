// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the first screen. The player picks their own sets once (neogeo.zip and each game's); the files
// the games read are unpacked into the app's own storage (RomImport), where the game reads them as the PC launcher's
// go.cpp has it read its folder (--rom-path). Then one card for each game (GameCard), all on one screen.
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
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.text.format.DateUtils;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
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
import java.util.Locale;

public class LauncherActivity extends Activity {
    private static final int PICK = 1;
    private static final int HEADER = 60; // dp: the title row and the edges
    private static final int[] COLORS = {Color.rgb(176, 74, 36), Color.rgb(196, 138, 34), Color.rgb(140, 44, 52),
        Color.rgb(48, 112, 84), Color.rgb(52, 92, 140), Color.rgb(104, 76, 136), Color.rgb(98, 118, 44)};
    private final List<Games.Game> games =
        new ArrayList<>(); // (those whose library this APK has: assets/games.txt, tools/android_apk.py)
    private final List<GameCard> cards = new ArrayList<>();
    private GameCard add;
    private TextView status;
    private ProgressBar working;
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
        build();
    }

    // Turned, resized or beside another app: the same screen with as many columns as suit it
    @Override
    public void onConfigurationChanged(Configuration now) {
        super.onConfigurationChanged(now);
        CharSequence message = status.getText();
        build();
        if (busy)
            status.setText(message);
        loadPictures();
    }

    private void build() {
        cards.clear();
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        int side = dp(14);
        box.setPadding(side, dp(8), side, dp(10));
        box.setClipChildren(false); // (a card in focus is a little larger than its place)
        box.setClipToPadding(false);
        box.addView(header());
        addCards(box);
        ScrollView scroll = new ScrollView(this);
        scroll.setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,
            new int[] {Color.rgb(44, 36, 26), Color.rgb(20, 18, 16), Color.rgb(12, 11, 10)}));
        scroll.setFillViewport(true); // The rows share the height; on a low screen they keep theirs, and it scrolls
        scroll.setVerticalScrollBarEnabled(false);
        scroll.addView(box);
        // (the app draws under Android's bars and the camera: what is to be read and touched stays beside them)
        scroll.setOnApplyWindowInsetsListener((v, all) -> {
            android.graphics.Insets i =
                all.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            v.setPadding(i.left, i.top, i.right, i.bottom);
            return WindowInsets.CONSUMED;
        });
        setContentView(scroll);
        GameScreen.hideBars(this);
        refresh();
    }

    private int dp(float size) {
        return Math.round(size * getResources().getDisplayMetrics().density);
    }

    private LinearLayout header() {
        LinearLayout row = new LinearLayout(this);
        row.setGravity(Gravity.CENTER_VERTICAL);
        TextView title = new TextView(this);
        title.setText("GunRun");
        title.setTextSize(24);
        title.setTypeface(Typeface.create("sans-serif-black", Typeface.ITALIC));
        title.setTextColor(GameCard.GOLD);
        title.setPadding(dp(2), 0, dp(16), 0);
        row.addView(title);
        working = new ProgressBar(this);
        row.addView(working, new LinearLayout.LayoutParams(dp(20), dp(20)));
        status = new TextView(this);
        status.setTextSize(14);
        status.setTextColor(Color.rgb(215, 212, 206));
        status.setPadding(dp(8), 0, dp(8), 0);
        row.addView(status, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));
        TextView help = new TextView(this);
        help.setText("?");
        help.setContentDescription(getString(R.string.help));
        help.setTextSize(18);
        help.setTypeface(Typeface.DEFAULT_BOLD);
        help.setTextColor(GameCard.GOLD);
        help.setGravity(Gravity.CENTER);
        GradientDrawable ring = new GradientDrawable();
        ring.setShape(GradientDrawable.OVAL);
        ring.setColor(Color.argb(40, 255, 255, 255));
        ring.setStroke(dp(1), GameCard.GOLD);
        help.setBackground(ring);
        help.setFocusable(true);
        help.setOnClickListener(v -> tell(getString(R.string.help), getString(R.string.controls), false));
        row.addView(help, new LinearLayout.LayoutParams(dp(40), dp(40)));
        return row;
    }

    private void addCards(LinearLayout box) {
        for (Games.Game g : games) {
            String sign = g.id.equals("mslug") ? "1" : g.id.substring("mslug".length()).toUpperCase(Locale.ROOT);
            GameCard card = new GameCard(this, g.title, sign, COLORS[cards.size() % COLORS.length]);
            card.setOnClickListener(v -> choose(g));
            cards.add(card);
        }
        add = new GameCard(this, getString(R.string.add), "+", Color.rgb(70, 62, 48));
        add.setOnClickListener(v -> pick());
        List<View> all = new ArrayList<>(cards);
        all.add(add);
        Configuration screen = getResources().getConfiguration();
        int columns = Pictures.columns(all.size(), screen.screenWidthDp, screen.screenHeightDp - HEADER);
        for (int from = 0; from < all.size(); from += columns) {
            LinearLayout row = new LinearLayout(this);
            row.setClipChildren(false);
            for (int i = from; i < Math.min(from + columns, all.size()); i++) { // (a short last row has wider cards)
                LinearLayout.LayoutParams share =
                    new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 1);
                share.setMargins(dp(5), dp(5), dp(5), dp(5));
                row.addView(all.get(i), share);
            }
            box.addView(row, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1));
        }
    }

    private void pick() {
        if (busy)
            return;
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("*/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        startActivityForResult(i, PICK);
    }

    // A message; with adds, also the way to the files
    private void tell(String title, String message, boolean adds) {
        AlertDialog.Builder builder =
            new AlertDialog.Builder(this).setTitle(title).setMessage(message).setPositiveButton(
                adds ? R.string.later : android.R.string.ok, null);
        if (adds)
            builder.setNeutralButton(R.string.add_sets, (dialog, which) -> pick());
        builder.show();
    }

    private SharedPreferences played() {
        return getSharedPreferences("played", MODE_PRIVATE); // Each game's id: when it was started last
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
        refresh();
        loadPictures();
        String ended = howItEnded();
        if (ended == null) {
            startAgain();
            return;
        }
        new AlertDialog.Builder(this)
            .setTitle(R.string.stopped)
            .setMessage(ended)
            .setPositiveButton(android.R.string.ok, null)
            .setNeutralButton(R.string.copy_text,
                (dialog, which) -> getSystemService(ClipboardManager.class)
                    .setPrimaryClip(ClipData.newPlainText("GunRun", ended)))
            .show();
    }

    // The last game ended to be started again, with other settings or another way to play
    private void startAgain() {
        if (busy || !chosenFile(this).isFile())
            return;
        Games.Game last = GameScreen.chosen(this);
        int[] again = Setup.takeAgain(Games.home(gamesFolder(this), last));
        if (again[0] != 0)
            start(last, again[0], again[1] == 1);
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

    private boolean ready(Games.Game g) {
        File dir = gamesFolder(this);
        return Games.missing(dir, g).isEmpty() && (!Games.neoGeo(g) || Games.missingBios(dir).isEmpty());
    }

    private void refresh() {
        File dir = gamesFolder(this);
        SharedPreferences played = played();
        Games.Game last = null;
        boolean any = false;
        for (Games.Game g : games) {
            any |= ready(g);
            if (ready(g) && played.getLong(g.id, 0) > (last == null ? 0 : played.getLong(last.id, 0)))
                last = g;
        }
        for (int i = 0; i < games.size(); i++) {
            Games.Game g = games.get(i);
            long time = played.getLong(g.id, 0);
            String line;
            if (!ready(g))
                line = getString(R.string.to_add, Games.missing(dir, g).isEmpty() ? "neogeo" : g.id);
            else if (!Games.damaged(dir, g).isEmpty())
                line = getString(R.string.damaged_short);
            else if (time == 0)
                line = getString(R.string.never_played);
            else
                line = getString(R.string.played, DateUtils.getRelativeTimeSpanString(time, System.currentTimeMillis(),
                    DateUtils.DAY_IN_MILLIS).toString().toLowerCase(Locale.getDefault()));
            cards.get(i).show(line, g == last ? getString(R.string.last_played) : null, ready(g));
            cards.get(i).setEnabled(!busy);
        }
        add.show(getString(R.string.add_line), any ? null : getString(R.string.begin_here), true);
        add.setEnabled(!busy);
        working.setVisibility(busy ? View.VISIBLE : View.GONE);
        if (!busy)
            status.setText(any ? R.string.choose : R.string.welcome);
    }

    // The game screens write them while another process runs: read again each time this screen comes back
    private void loadPictures() {
        new Thread(() -> {
            for (int i = 0; i < games.size(); i++) {
                Bitmap picture =
                    BitmapFactory.decodeFile(GameScreen.picture(gamesFolder(this), games.get(i)).getPath());
                int at = i;
                runOnUiThread(() -> cards.get(at).setPicture(picture));
            }
        }).start();
    }

    private void choose(Games.Game g) {
        if (busy)
            return;
        File dir = gamesFolder(this);
        List<String> bios = Games.neoGeo(g) ? Games.missingBios(dir) : new ArrayList<>();
        List<String> files = Games.missing(dir, g);
        List<String> hurt = Games.damaged(dir, g);
        StringBuilder text = new StringBuilder();
        // (all of them missing: the set was not added yet; some: a set of another version)
        if (files.size() == g.files.length / 2)
            text.append(getString(R.string.add_help, g.id));
        else if (!files.isEmpty())
            text.append(getString(R.string.missing, String.join(", ", files)));
        if (!bios.isEmpty())
            text.append(text.length() > 0 ? "\n\n" : "")
                .append(getString(R.string.bios_missing, String.join(", ", bios)));
        if (text.length() > 0) {
            tell(g.title, text.toString(), true);
        } else if (!hurt.isEmpty()) {
            new AlertDialog.Builder(this)
                .setTitle(g.title)
                .setMessage(getString(R.string.damaged, String.join(", ", hurt), g.id))
                .setPositiveButton(R.string.play, (dialog, which) -> start(g))
                .setNeutralButton(R.string.add_sets, (dialog, which) -> pick())
                .show();
        } else {
            start(g);
        }
    }

    // The game runs in a process of its own (AndroidManifest.xml): it is started once in it and never again. One still
    // closing gets two seconds to write its saves.
    private void start(Games.Game g) {
        start(g, 0, false);
    }

    private void start(Games.Game g, int how, boolean load) {
        if (busy)
            return;
        busy = true;
        status.setText(getString(R.string.starts, g.title));
        refresh();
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
                if (note == null) {
                    played().edit().putLong(g.id, System.currentTimeMillis()).apply();
                    startActivity(new Intent(this, screen(g))
                                      .putExtra(GameScreen.START, how)
                                      .putExtra(GameScreen.LOAD, load));
                } else {
                    tell(g.title, note, false);
                }
                refresh();
            });
        }).start();
    }

    private static Class<?> screen(Games.Game g) {
        if (!Games.neoGeo(g))
            return Game6Activity.class;
        return Games.newEngine(g) ? Game3Activity.class : GameActivity.class;
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus)
            GameScreen.hideBars(this);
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
        status.setText(R.string.copying);
        refresh();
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
                refresh();
                tell(getString(R.string.add), shown, false);
            });
        }).start();
    }
}
