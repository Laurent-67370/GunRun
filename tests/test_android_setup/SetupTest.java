// SPDX-License-Identifier: GPL-3.0-only
package local.gunrun;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.List;
import java.util.Map;

public final class SetupTest {
    private static int failed;

    private static void same(String what, Object found, Object wanted) {
        if (found.equals(wanted))
            return;
        failed++;
        System.out.println("FAIL " + what + ": " + found + ", not " + wanted);
    }

    private static void write(File file, String text) throws Exception {
        Files.write(file.toPath(), text.getBytes(StandardCharsets.UTF_8));
    }

    private static String read(File file) throws Exception {
        return new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).replace("\r", "");
    }

    private static File folder() throws Exception {
        return Files.createTempDirectory("setup").toFile();
    }

    public static void main(String[] args) throws Exception {
        first();
        changed();
        old();
        startedAgain();
        shapes();
        away();
        System.exit(failed == 0 ? 0 : 1);
    }

    // As the PC's launcher starts them, with nothing chosen
    private static void first() throws Exception {
        Map<String, String> one = new Setup(folder(), "mslug").variables(0, false);
        same("dips", one.get("MSLUG_DIPS"), "1 4 3 1 60 0");
        same("more dips", one.get("SLUG_DIPS_MORE"), "- - 1 -");
        same("now", one.get("SLUG_NOW"), "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0");
        same("setup", one.get("SLUG_SETUP"), "1 2 1 1");
        same("title", one.get("SLUG_BOOT"), "1212");
        same("no save", one.get("SLUG_LOAD"), "");
        same("volume", one.get("SLUG_VOLUME"), "100");
        Map<String, String> four = new Setup(folder(), "mslug4").variables(0, false);
        same("width", four.get("NEOGEOMP_WIDTH"), "400");
        same("no setup", four.containsKey("SLUG_SETUP"), false);
    }

    private static void changed() throws Exception {
        File home = folder();
        write(Setup.settings(home), "[keyboard1]\nstart=1\n\n[features]\ntouch_controls=1\nlives=2\n\n[other]\nlives=7\n");
        write(Setup.choices(home), "speed=1\ndifficulty=7\nlives=4\ncoins=1\nshow_level=1\ngame_language=1\n"
            + "volume=3\nfullscreen=1\nshape=-1\n");
        Setup setup = new Setup(home, "mslugx");
        same("file", read(Setup.settings(home)),
            "[keyboard1]\nstart=1\n\n[features]\ntouch_controls=1\nlives=4\nspeed=1\ndifficulty=7\ncoins=1\n"
                + "show_level=1\ngame_language=1\nvolume=3\n\n[other]\nlives=7\n");
        same("taken once", Setup.choices(home).exists(), false);
        Map<String, String> all = setup.variables(0, false);
        same("dips", all.get("MSLUG_DIPS"), "0 8 5 1 60 1");
        same("more dips", all.get("SLUG_DIPS_MORE"), "- - 1 0");
        same("now", all.get("SLUG_NOW"), "0 0 1 0 7 4 0 0 0 0 1 0 0 1 1");
        same("title", all.get("SLUG_BOOT"), "260");
        same("volume", all.get("SLUG_VOLUME"), "70");
        same("scores", all.get("SLUG_ATTACK_BOARD"), "other");
        same("attack", setup.variables(Setup.ATTACK, false).get("MSLUG_DIPS"), "0 4 3 1 60 1");
        write(Setup.settings(home), "[features]\nlives=99\nspeed=x\nshow_level=\n");
        same("not a choice", new Setup(home, "mslugx").variables(0, false).get("MSLUG_DIPS"), "1 4 3 1 60 0");
    }

    // The settings of 0.23
    private static void old() throws Exception {
        File home = folder();
        write(new File(home, "deck.ini"), "0 2 1 1 6 5 0 80 1\n");
        Setup.takeOldSettings(home, true);
        Map<String, String> all = new Setup(home, "mslug").variables(0, false);
        same("dips", all.get("MSLUG_DIPS"), "1 6 5 0 80 1");
        same("setup", all.get("SLUG_SETUP"), "0 2 1 1");
        write(new File(home, "deck.ini"), "1 2 1 1 1 1 1 60 0\n");
        Setup.takeOldSettings(home, true);
        same("once", new Setup(home, "mslug").variables(0, false).get("MSLUG_DIPS"), "1 6 5 0 80 1");
    }

    private static void startedAgain() throws Exception {
        File home = folder();
        Setup now = new Setup(home, "mslug");
        now.leaveAgain(0);
        same("ended", Setup.takeAgain(home)[0], 0);
        now.leaveAgain(Setup.AGAIN);
        int[] again = Setup.takeAgain(home);
        same("again", List.of(again[0], again[1]), List.of(77, 1));
        same("once", Setup.takeAgain(home)[0], 0);
        now.leaveAgain(Setup.SPEEDRUN);
        again = Setup.takeAgain(home);
        same("speedrun", List.of(again[0], again[1]), List.of(80, 0));
        write(Setup.choices(home), "game_language=1\n");
        now.leaveAgain(Setup.AGAIN);
        again = Setup.takeAgain(home);
        same("another language", List.of(again[0], again[1]), List.of(77, 0));
    }

    // Taken away by Android in the middle of a game
    private static void away() throws Exception {
        File home = folder();
        Setup now = new Setup(home, "mslug");
        File save = new File(home, "mslug-100.slot");
        write(save, "");
        same("never away", now.left() == null, true);
        Setup.away(home, true);
        same("away", now.left(), save);
        save.setLastModified(System.currentTimeMillis() - 60000);
        same("an older autosave", now.left() == null, true);
        write(save, "");
        Setup.away(home, false);
        same("back", now.left() == null, true);
    }

    // Screen shape, Play area and Machine: a save folder for each kind of save, and the way back to its place
    private static void shapes() throws Exception {
        File games = folder(), home = new File(games, "mslugx");
        home.mkdirs();
        write(Setup.settings(home), "[features]\nshape=1\narea=1\npicture=1\n");
        Setup original = new Setup(home, "mslugx");
        Map<String, String> all = original.variables(0, false);
        same("16:10", all.get("SLUG_SETUP"), "1 1 0 1");
        same("now", all.get("SLUG_NOW"), "1 1 0 1 0 0 0 0 0 0 0 0 0 0 0");
        same("stretched", all.get("SLUG_STRETCH"), "1");
        same("kind", all.get("SLUG_ATTACK_KIND"), "area=original shape=16:10 machine=arcade");
        same("saves", all.get("SLUG_HOME"), new File(home, "saves/original").getPath());
        same("start", original.variables(81, false).get("SLUG_START"), "bossrush");
        same("one boss", original.variables(84, false).get("SLUG_START"), "bossrush3");
        original.saves().mkdirs();
        write(Setup.settings(home), "[features]\nshape=0\n");
        original.leaveAgain(Setup.AGAIN);
        same("the other area, first time", Setup.takeAgain(home)[1], 0);
        Setup full = new Setup(home, "mslugx");
        same("saves of the full width", full.saves(), home);
        write(Setup.settings(home), "[features]\nshape=2\n");
        full.leaveAgain(Setup.AGAIN);
        same("back where the player was", Setup.takeAgain(home)[1], 1);
        same("4:3", new Setup(home, "mslugx").variables(0, false).get("SLUG_SETUP"), "1 0 0 1");
        new Setup(home, "mslugx").leaveAgain(Setup.AGAIN);
        same("4:3 has the same saves as Original", Setup.takeAgain(home)[1], 1);
        // The home console, without its system ROM and with it
        write(Setup.settings(home), "[features]\nsystem_mode=1\n");
        Setup console = new Setup(home, "mslugx");
        same("no ROM", console.backToArcade(), true);
        same("written", read(Setup.settings(home)), "[features]\nsystem_mode=0\n");
        new File(games, "bios").mkdirs();
        write(new File(games, "bios/neo-po.bin"), "");
        File three = new File(games, "mslug3");
        three.mkdirs();
        write(Setup.settings(three), "[features]\nsystem_mode=aes\nshape=1\narea=1\n");
        console = new Setup(three, "mslug3");
        same("a ROM", console.backToArcade(), false);
        all = console.variables(0, false);
        same("AES", all.get("SLUG_AES"), "neo-po.bin");
        same("360", all.get("NEOGEOMP_WIDTH") + all.get("NEOGEOMP_EXTENDED") + all.get("NEOGEOMP_REACH"), "36010");
        same("its saves", console.saves(), new File(three, "saves/original-console"));
        same("full width's", new Setup(new File(games, "mslug5"), "mslug5").saves(), new File(games, "mslug5/saves"));
    }
}
