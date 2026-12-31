// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the first screen. The player picks their own sets once (neogeo.zip and each game's); the files
// the games read are unpacked into the app's own storage (RomImport), where the game reads them as the PC launcher's
// go.cpp has it read its folder (--rom-path). It looks like the PC launcher's Library: a tall strip for each game
// (GameSlot), and beside them what to do with the one picked.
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
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.text.SpannableString;
import android.text.format.DateUtils;
import android.text.style.ForegroundColorSpan;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.widget.ImageView;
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
    private static final int[] COLORS = {Color.rgb(176, 74, 36), Color.rgb(196, 138, 34), Color.rgb(140, 44, 52),
        Color.rgb(48, 112, 84), Color.rgb(52, 92, 140), Color.rgb(104, 76, 136), Color.rgb(98, 118, 44)};
    private final List<Games.Game> games =
        new ArrayList<>(); // (those whose library this APK has: assets/games.txt, tools/android_apk.py)
    private final List<GameSlot> slots = new ArrayList<>();
    private Games.Game picked;
    private PlateButton play, attack, race;
    private TextView status, state;
    private View title;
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
        slots.clear();
        if (picked == null)
            picked = lastPlayed();
        Configuration screen = getResources().getConfiguration();
        boolean wide = screen.screenWidthDp >= 600 && screen.screenWidthDp > screen.screenHeightDp;
        LinearLayout main = new LinearLayout(this);
        main.setOrientation(wide ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
        main.setPadding(dp(12), dp(8), dp(12), dp(8));
        int full = LinearLayout.LayoutParams.MATCH_PARENT, own = LinearLayout.LayoutParams.WRAP_CONTENT;
        LinearLayout select = select(wide ? screen.screenWidthDp * 2 / 3 : screen.screenWidthDp);
        main.addView(select, new LinearLayout.LayoutParams(wide ? 0 : full, wide ? full : 0, 1));
        int across = dp(Math.max(270, Math.min(400, screen.screenWidthDp * 3 / 10)));
        LinearLayout.LayoutParams beside = new LinearLayout.LayoutParams(wide ? across : full, own);
        beside.gravity = Gravity.CENTER_VERTICAL;
        beside.setMargins(wide ? dp(14) : 0, wide ? 0 : dp(8), 0, 0);
        main.addView(panel(), beside);

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true); // The strips take the height there is; on a low screen they keep theirs
        scroll.setVerticalScrollBarEnabled(false);
        scroll.addView(main);
        LinearLayout all = new LinearLayout(this);
        all.setOrientation(LinearLayout.VERTICAL);
        all.setBackground(Arcade.camouflage(getResources().getDisplayMetrics().density));
        all.addView(header(screen.screenWidthDp >= 560));
        all.addView(new View(this) {
            private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
            @Override
            protected void onDraw(Canvas canvas) {
                Arcade.stripe(canvas, paint, 0, 0, getWidth(), getHeight());
            }
        }, new LinearLayout.LayoutParams(full, dp(5)));
        all.addView(scroll, new LinearLayout.LayoutParams(full, 0, 1));
        // (the app draws under Android's bars and the camera: what is to be read and touched stays beside them)
        all.setOnApplyWindowInsetsListener((v, insets) -> {
            android.graphics.Insets i =
                insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            v.setPadding(i.left, i.top, i.right, i.bottom);
            return WindowInsets.CONSUMED;
        });
        setContentView(all);
        GameScreen.hideBars(this);
        refresh();
        if (!games.isEmpty())
            slots.get(games.indexOf(picked)).requestFocus(); // (for a gamepad: a finger leaves nothing in focus)
    }

    private int dp(float size) {
        return Math.round(size * getResources().getDisplayMetrics().density);
    }

    private TextView words(float size, int color) {
        TextView view = new TextView(this);
        view.setTextSize(size);
        view.setTextColor(color);
        return view;
    }

    private PlateButton button(boolean large, int words, View.OnClickListener act) {
        PlateButton button = new PlateButton(this, large);
        button.show(getString(words));
        button.setOnClickListener(act);
        return button;
    }

    private LinearLayout header(boolean roomy) {
        LinearLayout row = new LinearLayout(this);
        row.setGravity(Gravity.CENTER_VERTICAL);
        row.setPadding(dp(12), dp(3), dp(12), dp(3));
        row.setBackgroundColor(Arcade.PANEL);
        ImageView logo = new ImageView(this);
        logo.setImageResource(R.drawable.logo);
        logo.setContentDescription("GunRun");
        row.addView(logo, new LinearLayout.LayoutParams(dp(90), dp(44)));
        working = new ProgressBar(this);
        LinearLayout.LayoutParams small = new LinearLayout.LayoutParams(dp(20), dp(20));
        small.setMargins(dp(12), 0, 0, 0);
        row.addView(working, small);
        status = words(13, Arcade.QUIET);
        status.setMaxLines(2);
        status.setPadding(dp(12), 0, dp(8), 0);
        row.addView(status, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));
        row.addView(button(false, roomy ? R.string.add : R.string.add_short, v -> pick()));
        View help =
            button(false, R.string.help, v -> tell(getString(R.string.help), getString(R.string.controls), false));
        LinearLayout.LayoutParams last = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        last.setMargins(dp(8), 0, 0, 0);
        row.addView(help, last);
        return row;
    }

    // Words in the gold letters, as large as fit
    private View arcade(java.util.function.Supplier<String> words, float unit, boolean centered) {
        View view = new View(this) {
            private final Paint paint = new Paint();
            @Override
            protected void onDraw(Canvas canvas) {
                String now = words.get();
                float size = Arcade.unit(now, getWidth() - dp(6), dp(unit));
                float left = centered ? (getWidth() - Arcade.width(now) * size) / 2 : dp(2);
                Arcade.words(canvas, paint, now, left, (getHeight() - 7 * size) / 2, size, 0);
            }
        };
        view.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO); // (what it says is said elsewhere)
        view.setMinimumHeight(dp(unit * 7 + 6));
        return view;
    }

    // The strips: in one row, or in two where they would be too narrow for a finger
    private LinearLayout select(int width) {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        int full = LinearLayout.LayoutParams.MATCH_PARENT;
        box.addView(arcade(() -> getString(R.string.choose), 3, true), new LinearLayout.LayoutParams(full, dp(30)));
        for (Games.Game g : games) {
            String sign = g.id.equals("mslug") ? "1" : g.id.substring("mslug".length()).toUpperCase(Locale.ROOT);
            GameSlot slot = new GameSlot(this, g.title, sign, COLORS[slots.size() % COLORS.length]);
            slot.setOnClickListener(v -> {
                if (picked == g)
                    choose(g, 0); // A second press on the one picked plays it
                else
                    pickGame(g);
            });
            slot.setOnFocusChangeListener((v, focus) -> {
                if (focus && picked != g)
                    pickGame(g);
            });
            slots.add(slot);
        }
        int columns = width / Math.max(1, slots.size()) >= 64 ? slots.size() : (slots.size() + 1) / 2;
        for (int from = 0; from < slots.size(); from += columns) {
            LinearLayout row = new LinearLayout(this);
            row.setGravity(Gravity.CENTER_HORIZONTAL);
            row.setWeightSum(columns);
            for (int i = from; i < Math.min(from + columns, slots.size()); i++)
                row.addView(slots.get(i), new LinearLayout.LayoutParams(0, full, 1));
            box.addView(row, new LinearLayout.LayoutParams(full, 0, 1));
        }
        return box;
    }

    // What to do with the game picked
    private LinearLayout panel() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(16), dp(16), dp(16), dp(16));
        box.setBackground(Arcade.panel(getResources().getDisplayMetrics().density));
        int full = LinearLayout.LayoutParams.MATCH_PARENT, own = LinearLayout.LayoutParams.WRAP_CONTENT;
        title = arcade(() -> picked == null ? "" : picked.title, 2, false);
        box.addView(title, new LinearLayout.LayoutParams(full, dp(20)));
        state = words(13, Arcade.QUIET);
        state.setPadding(dp(1), dp(4), 0, dp(10));
        box.addView(state);
        play = button(true, R.string.play_large, v -> choose(picked, 0));
        box.addView(play, new LinearLayout.LayoutParams(full, own));
        LinearLayout ways = new LinearLayout(this);
        attack = button(false, R.string.attack, v -> choose(picked, Setup.ATTACK));
        race = button(false, R.string.race, v -> choose(picked, Setup.SPEEDRUN));
        LinearLayout.LayoutParams left = new LinearLayout.LayoutParams(0, own, 1);
        left.setMargins(0, dp(8), dp(4), 0);
        LinearLayout.LayoutParams right = new LinearLayout.LayoutParams(0, own, 1);
        right.setMargins(dp(4), dp(8), 0, 0);
        ways.addView(attack, left);
        ways.addView(race, right);
        box.addView(ways);
        TextView hint = words(12, Arcade.QUIET);
        hint.setText(R.string.settings_hint);
        hint.setPadding(dp(1), dp(12), 0, 0);
        box.addView(hint);
        return box;
    }

    private void pickGame(Games.Game g) {
        picked = g;
        refresh();
    }

    // The one ready to play that was played last, or the first
    private Games.Game lastPlayed() {
        Games.Game last = games.isEmpty() ? null : games.get(0);
        long latest = 0;
        for (Games.Game g : games) {
            long time = played().getLong(g.id, 0);
            if (time > latest && ready(g)) {
                latest = time;
                last = g;
            }
        }
        return last;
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
        if (again[0] != 0) {
            picked = last;
            start(last, again[0], again[1] == 1);
        }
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

    private String line(Games.Game g) {
        File dir = gamesFolder(this);
        long time = played().getLong(g.id, 0);
        if (!ready(g))
            return getString(R.string.to_add, Games.missing(dir, g).isEmpty() ? "neogeo" : g.id);
        if (!Games.damaged(dir, g).isEmpty())
            return getString(R.string.damaged_short);
        if (time == 0)
            return getString(R.string.never_played);
        return getString(R.string.played,
            DateUtils.getRelativeTimeSpanString(time, System.currentTimeMillis(), DateUtils.DAY_IN_MILLIS)
                .toString()
                .toLowerCase(Locale.getDefault()));
    }

    private void refresh() {
        boolean any = false;
        for (int i = 0; i < games.size(); i++) {
            Games.Game g = games.get(i);
            any |= ready(g);
            slots.get(i).show(line(g), ready(g), g == picked);
            slots.get(i).setEnabled(!busy);
        }
        working.setVisibility(busy ? View.VISIBLE : View.GONE);
        if (!busy)
            status.setText(any ? "" : getString(R.string.welcome));
        if (picked == null)
            return;
        boolean ready = ready(picked);
        title.invalidate();
        SpannableString words = new SpannableString("●  " + Games.year(picked) + " · " + line(picked));
        words.setSpan(new ForegroundColorSpan(ready ? Color.rgb(140, 200, 90) : Arcade.GOLD), 0, 1, 0);
        state.setText(words);
        play.show(getString(ready ? R.string.play_large : R.string.add_large));
        play.setEnabled(!busy);
        for (PlateButton way : new PlateButton[] {attack, race}) {
            way.setVisibility(Games.neoGeo(picked) ? View.VISIBLE : View.GONE); // (6 has no such ways to play)
            way.setEnabled(ready && !busy);
        }
    }

    // The game screens write them while another process runs: read again each time this screen comes back
    private void loadPictures() {
        new Thread(() -> {
            for (int i = 0; i < games.size(); i++) {
                Bitmap picture =
                    BitmapFactory.decodeFile(GameScreen.picture(gamesFolder(this), games.get(i)).getPath());
                int at = i;
                runOnUiThread(() -> slots.get(at).setPicture(picture));
            }
        }).start();
    }

    // how: 0, Setup.ATTACK or Setup.SPEEDRUN
    private void choose(Games.Game g, int how) {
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
                .setPositiveButton(R.string.play, (dialog, which) -> start(g, how, false))
                .setNeutralButton(R.string.add_sets, (dialog, which) -> pick())
                .show();
        } else {
            start(g, how, false);
        }
    }

    // The game runs in a process of its own (AndroidManifest.xml): it is started once in it and never again. One still
    // closing gets two seconds to write its saves.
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
