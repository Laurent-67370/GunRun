// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: what the PC's launcher (launcher/slug/go.cpp) tells the games about their settings, so that they
// open the same menu here. The settings are in the game's folder, in settings.ini, by the same names. 3, 4 and 5 write
// it themselves; 1, 2 and X leave what was changed in choices.txt. Plain Java, for the checks on a PC.
package local.gunrun;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

final class Setup {
    // How a game ends that wants to be started again
    static final int AGAIN = 77, ATTACK = 78, TITLE = 79, SPEEDRUN = 80, BOSS_RUSH = 81;
    // From BOSS_RUSH + 1 on: against the boss of Mission 1, 2 ... alone
    private static final int LAST_BOSS = BOSS_RUSH + 7;

    private static final String[] OPERATOR = {
        "blood", "continues", "play_time", "coins", "demo_sound", "how_to_play", "show_level", "game_language"};
    // The board's numbers for each choice; the first one is what the arcades had
    private static final int[] LEVELS = {4, 1, 2, 3, 5, 6, 7, 8}, LIVES = {3, 1, 2, 4, 5, 6, 7, 8, 9};
    private static final String[] LANGUAGES = {" -", " 0", " 2", " 3"};
    private static final String SECTION = "[features]";

    private final File home;
    private final String game;
    private final Map<String, Integer> values = new LinkedHashMap<>();

    Setup(File home, String game) throws IOException {
        this.home = home;
        this.game = game;
        takeChoices(home);
        for (String line : section(lines(settings(home)))) {
            int equals = line.indexOf('=');
            if (equals > 0 && line.substring(equals + 1).trim().matches("\\d{1,3}"))
                values.put(line.substring(0, equals).trim(), Integer.parseInt(line.substring(equals + 1).trim()));
        }
    }

    static File settings(File home) {
        return new File(home, "settings.ini");
    }

    static File choices(File home) {
        return new File(home, "choices.txt");
    }

    static File again(File home) {
        return new File(home, "again.txt");
    }

    static boolean startsAgain(int code) {
        return code >= AGAIN && code <= LAST_BOSS;
    }

    private static String begins(int start) {
        if (start == ATTACK)
            return "attack";
        if (start == SPEEDRUN)
            return "speedrun";
        if (start < BOSS_RUSH || start > LAST_BOSS)
            return "";
        return "bossrush" + (start > BOSS_RUSH ? String.valueOf(start - BOSS_RUSH) : "");
    }

    private static List<String> lines(File file) throws IOException {
        if (!file.isFile())
            return new ArrayList<>();
        return new ArrayList<>(Files.readAllLines(file.toPath(), StandardCharsets.UTF_8));
    }

    private static List<String> section(List<String> all) {
        int start = all.indexOf(SECTION);
        return start < 0 ? new ArrayList<>() : all.subList(start + 1, end(all, start));
    }

    private static int end(List<String> all, int start) {
        int end = start + 1;
        while (end < all.size() && !all.get(end).startsWith("["))
            end++;
        return end;
    }

    // Everything else in the file stays as it was
    static void write(File home, Map<String, Integer> changes) throws IOException {
        List<String> all = lines(settings(home));
        if (!all.contains(SECTION)) {
            if (!all.isEmpty())
                all.add("");
            all.add(SECTION);
        }
        int start = all.indexOf(SECTION);
        for (Map.Entry<String, Integer> change : changes.entrySet()) {
            String line = change.getKey() + "=" + change.getValue();
            int end = end(all, start), at = start + 1;
            while (at < end && !all.get(at).replace(" ", "").startsWith(change.getKey() + "="))
                at++;
            if (at < end) {
                all.set(at, line);
                continue;
            }
            while (all.get(at - 1).isEmpty())
                at--;
            all.add(at, line);
        }
        File part = new File(home, "settings.part");
        Files.write(part.toPath(), all, StandardCharsets.UTF_8);
        if (!part.renameTo(settings(home)))
            throw new IOException("cannot write " + settings(home));
    }

    // What the menu of 1, 2 and X changed
    private static void takeChoices(File home) throws IOException {
        Map<String, Integer> changes = new LinkedHashMap<>();
        for (String line : lines(choices(home)))
            if (line.matches("[a-z_]+=\\d{1,3}") && !line.startsWith("fullscreen="))
                changes.put(line.replaceAll("=.*", ""), Integer.parseInt(line.replaceAll(".*=", "")));
        if (!changes.isEmpty())
            write(home, changes);
        choices(home).delete();
    }

    // The settings of the short menu that 1, 2 and X had on the phone before, once: speed, view, shape, free play,
    // difficulty, lives, continue, time limit, show level. (Their volume is still in player.ini)
    static void takeOldSettings(File home, boolean showsLevel) throws IOException {
        if (settings(home).exists())
            return;
        Map<String, Integer> found = new LinkedHashMap<>();
        List<String> old = lines(new File(home, "deck.ini"));
        String[] now = old.isEmpty() ? new String[0] : old.get(0).trim().split("\\s+");
        int[] numbers = new int[9];
        boolean good = now.length == numbers.length;
        for (int i = 0; good && i < now.length; i++) {
            good = now[i].matches("\\d{1,2}");
            numbers[i] = good ? Integer.parseInt(now[i]) : 0;
        }
        if (good) {
            found.put("speed", numbers[0] == 1 ? 0 : 1);
            found.put("coins", numbers[3] == 1 ? 0 : 1);
            found.put("difficulty", place(LEVELS, numbers[4]));
            found.put("lives", place(LIVES, numbers[5]));
            found.put("continues", numbers[6] == 1 ? 0 : 1);
            found.put("play_time", Math.max(0, Math.min(3, (numbers[7] - 60) / 10)));
            if (numbers[8] == 1)
                found.put("show_level", showsLevel ? 2 : 1);
        }
        write(home, found);
    }

    private static int place(int[] list, int wanted) {
        for (int i = 0; i < list.length; i++)
            if (list[i] == wanted)
                return i;
        return 0;
    }

    private int value(String name, int choices) {
        Integer value = values.get(name);
        return value == null || value >= choices ? 0 : value;
    }

    private int operator(String name) {
        return value(name, name.equals("play_time") || name.equals("game_language") ? 4
                : name.equals("show_level")                                         ? 3
                                                                                    : 2);
    }

    boolean fast() {
        return value("speed", 2) == 0;
    }

    int language() {
        return operator("game_language");
    }

    private boolean newEngine() {
        return game.equals("mslug3") || game.equals("mslug4") || game.equals("mslug5");
    }

    // start: how the last game ended, or 0. An empty value takes the variable away
    Map<String, String> variables(int start, boolean load) {
        Map<String, String> all = new LinkedHashMap<>();
        boolean attack = start == ATTACK;
        int level = value("difficulty", LEVELS.length), lives = value("lives", LIVES.length);
        int time = operator("play_time");
        all.put("SLUG_PHONE", "1");
        all.put("SLUG_LOAD", load ? "0" : "");
        all.put("SLUG_START", begins(start));
        File scores = newEngine() ? new File(home, "saves") : home;
        all.put("SLUG_ATTACK_TABLE", new File(scores, "score_attack.txt").getPath());
        all.put("SLUG_ATTACK_KIND",
            "area=full shape=16:9 machine=arcade" + (game.equals("mslug2") ? " version=original" : ""));
        boolean usual = level == 0 && lives == 0 && time == 0;
        all.put("SLUG_ATTACK_BOARD", usual ? "" : attack ? "run" : "other");
        all.put("SLUG_RUN_LEVEL", String.valueOf(LEVELS[level]));
        all.put("SLUG_RUN_LIVES", String.valueOf(LIVES[lives]));
        all.put("MSLUG_DIPS",
            (operator("coins") == 0 ? "1 " : "0 ") + LEVELS[attack ? 0 : level] + " " + LIVES[attack ? 0 : lives]
                + (operator("continues") == 0 ? " 1 " : " 0 ") + (60 + 10 * (attack ? 0 : time))
                + (operator("show_level") == (game.equals("mslug") ? 2 : 1) ? " 1" : " 0"));
        all.put("SLUG_DIPS_MORE",
            (operator("demo_sound") == 0 ? "-" : "0") + (operator("how_to_play") == 0 ? " -" : " 0")
                + (operator("blood") == 0 ? " 1" : " 0") + LANGUAGES[language()]);
        all.put("SLUG_LANGUAGES", game.equals("mslug5") ? "2" : "");
        all.put("SLUG_VOLUME", String.valueOf(100 - 10 * value("volume", 11)));
        // The picture is always 16:9, the play area the full width and the machine the arcade's
        StringBuilder now = new StringBuilder("0 0 " + value("speed", 2) + " 0 " + level + " " + lives + " 0");
        for (String name : OPERATOR)
            now.append(' ').append(operator(name));
        all.put("SLUG_NOW", now.toString());
        all.put("SLUG_CHOICES", choices(home).getPath());
        if (newEngine()) {
            all.put("NEOGEOMP_WIDTH", "400");
            all.put("NEOGEOMP_EXTENDED", "1");
        } else {
            all.put("SLUG_SETUP", (fast() ? "1" : "0") + " 2 1 1");
            all.put("SLUG_BOOT", value("boot", 2) == 0 ? titleAt() : "");
        }
        return all;
    }

    // The frames to skip, up to the last empty picture before the title
    private String titleAt() {
        if (game.equals("mslug"))
            return language() == 1 ? (fast() ? "1512" : "1620") : fast() ? "1212" : "1320";
        if (game.equals("mslugx"))
            return fast() ? "176" : "260";
        return fast() ? "816" : "958";
    }

    // The game ended with this code: what the first screen reads to start it again, or nothing.
    // "77 0" goes on where the player was: not in another language, which the saved game's texts would not have
    static void leaveAgain(File home, String game, int code, int languageBefore) throws IOException {
        if (!startsAgain(code))
            return;
        boolean load = code == AGAIN && new Setup(home, game).language() == languageBefore;
        Files.write(again(home).toPath(), (code + (load ? " 0" : "")).getBytes(StandardCharsets.UTF_8));
    }

    // {the code or 0, 1 to load the place the player was at}, once
    static int[] takeAgain(File home) {
        int[] found = {0, 0};
        try {
            List<String> all = lines(again(home));
            if (!all.isEmpty() && all.get(0).matches("\\d\\d( 0)?")) {
                found[0] = Integer.parseInt(all.get(0).substring(0, 2));
                found[1] = all.get(0).length() > 2 ? 1 : 0;
            }
        } catch (IOException e) {
            return found;
        }
        again(home).delete();
        return found;
    }
}
