// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the saves a game has for its settings as they are now (recomp-common/state_slots.h). Plain Java,
// for the checks on a PC.
package local.gunrun;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

final class Saves {
    // 1, 2, X: mslug.slot is number 1, mslug-7.slot 7; 6: mslug6-7.slot; 3, 4, 5: state7.bin
    private static final Pattern NAME = Pattern.compile("[a-z0-9]+?(?:-(\\d+))?\\.slot|state(\\d+)\\.bin");

    static final class Save {
        final File file;
        final int slot; // (0: where the player left off, 100: the autosave)
        final long when;
        final String where; // "Mission 2", "" not known
        Save(File file, int slot) {
            this.file = file;
            this.slot = slot;
            long time = file.lastModified();
            String place = "";
            try {
                for (String line : Files.readAllLines(new File(file.getPath() + ".info").toPath(), StandardCharsets.UTF_8))
                    if (line.matches("when=\\d{1,12}"))
                        time = 1000 * Long.parseLong(line.substring(5));
                    else if (line.startsWith("where="))
                        place = line.substring(6);
            } catch (IOException e) {
                place = ""; // (none was written)
            }
            when = time;
            where = place;
        }
    }

    // Null: none
    static Save newest(File folder) {
        Save newest = null;
        File[] all = folder.listFiles();
        for (File file : all == null ? new File[0] : all) {
            Matcher name = NAME.matcher(file.getName());
            if (!file.isFile() || !name.matches())
                continue;
            String slot = name.group(1) != null ? name.group(1) : name.group(2) != null ? name.group(2) : "1";
            Save one = new Save(file, Integer.parseInt(slot));
            if (newest == null || one.when > newest.when)
                newest = one;
        }
        return newest;
    }
}
