// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the names the game reads its files by (LauncherActivity unpacks the player's sets with them).
package local.gunrun;

final class RomNames {
    // Older sets (MAME before 0.142, some FinalBurn ones) name the cartridge's chips 201-p1.bin, 201-c1.bin ...: the game reads them by
    // the names of today's sets, 201-p1.p1, 201-c1.c1 ... (the part after the dash, again as the extension). Other names stay as they are.
    static String gunRun(String name) {
        int dot = name.lastIndexOf('.'), dash = name.lastIndexOf('-');
        if (dot < 0 || dash < 0 || dash > dot) return name;
        String ext = name.substring(dot + 1), part = name.substring(dash + 1, dot);
        if (!(ext.equals("bin") || ext.equals("rom"))) return name;
        if (!part.matches("[cmpsv][0-9]+") || !name.matches("[0-9]{3}-.*")) return name; // (a cartridge chip: 201-p1 ...)
        return name.substring(0, dot + 1) + part;
    }
}
