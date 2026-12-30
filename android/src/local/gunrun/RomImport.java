// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: a zip the player chose, unpacked into the games' folders (Games.place). Only files a game reads are kept. No
// Android in here: tests/test_android_games runs it on a PC.
package local.gunrun;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

final class RomImport {
    int kept, unknown;

    void zip(InputStream in, File games) throws IOException {
        if (!games.isDirectory() && !games.mkdirs()) throw new IOException("cannot make " + games);
        File part = new File(games, "import.part");
        byte[] buf = new byte[1 << 16];
        try (ZipInputStream zip = new ZipInputStream(in)) {
            for (ZipEntry e; (e = zip.getNextEntry()) != null;) {
                if (e.isDirectory()) continue;
                CRC32 crc = new CRC32();
                try (OutputStream o = new FileOutputStream(part)) {
                    for (int k; (k = zip.read(buf)) > 0;) { o.write(buf, 0, k); crc.update(buf, 0, k); }
                }
                File to = Games.place(games, crc.getValue());
                if (to == null) { unknown++; continue; }
                File dir = to.getParentFile();
                if (!dir.isDirectory() && !dir.mkdirs() || !part.renameTo(to)) throw new IOException("cannot write " + to);
                kept++;
            }
        } finally {
            part.delete();
        }
    }
}
