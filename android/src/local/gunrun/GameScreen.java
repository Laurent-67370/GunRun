// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: what the two game activities share (GameActivity for SDL 2, Game3Activity for SDL 3).
package local.gunrun;

import android.app.Activity;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

final class GameScreen {
    static Games.Game chosen(Activity activity) {
        try {
            byte[] id = Files.readAllBytes(LauncherActivity.chosenFile(activity).toPath());
            Games.Game game = Games.byId(new String(id, StandardCharsets.UTF_8).trim());
            if (game != null)
                return game;
        } catch (IOException e) {
            Log.e("GunRun", "chosen.txt", e);
        }
        return Games.ALL[0];
    }

    static void variable(String name, String value) {
        try {
            Os.setenv(name, value, true);
        } catch (ErrnoException e) {
            Log.e("GunRun", name, e);
        }
    }

    static void addControls(Activity activity, ViewGroup layout, TouchPad.Keys keys) {
        if (layout == null)
            return;
        int all = ViewGroup.LayoutParams.MATCH_PARENT;
        boolean weapon = chosen(activity).id.equals("mslug6");
        layout.addView(new TouchPad(activity, keys, weapon), new ViewGroup.LayoutParams(all, all));
    }

    static void hideBars(Activity activity) {
        WindowInsetsController bars = activity.getWindow().getInsetsController();
        if (bars == null)
            return;
        bars.hide(WindowInsets.Type.systemBars());
        bars.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }
}
