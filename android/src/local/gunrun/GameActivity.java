// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the game. SDL 2's activity loads libSDL2.so and libmslug.so (games12/build.py, SLUG_TARGET=android) and calls the
// library's main with the arguments the PC launcher gives it (launcher/slug/go.cpp): the folder with the player's files. The saves and
// player.ini go into the app's own storage (SLUG_HOME, SLUG_SETTINGS). Over SDL's surface: the touch controls (TouchPad).
package local.gunrun;

import android.os.Bundle;
import android.system.Os;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

import java.io.File;

import org.libsdl.app.SDLActivity;

public class GameActivity extends SDLActivity {
    @Override
    protected void onCreate(Bundle saved) {
        File home = LauncherActivity.gameFolder(this);
        home.mkdirs();
        try {
            Os.setenv("SLUG_HOME", home.getAbsolutePath(), true);
            Os.setenv("SLUG_SETTINGS", new File(home, "player.ini").getAbsolutePath(), true);
        } catch (Exception e) {
            android.util.Log.e("GunRun", "setenv", e);
        }
        super.onCreate(saved);
        if (mLayout != null)
            mLayout.addView(new TouchPad(this),
                    new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        hideBars();
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) hideBars();
    }

    private void hideBars() {
        WindowInsetsController c = getWindow().getInsetsController();
        if (c == null) return;
        c.hide(WindowInsets.Type.systemBars());
        c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }

    @Override
    protected String[] getLibraries() { return new String[] {"SDL2", "mslug"}; }

    @Override
    protected String getMainFunction() { return "main"; } // (window.c has SDL_MAIN_HANDLED: the game's own main)

    @Override
    protected String[] getArguments() {
        String files = LauncherActivity.romFolder(this).getAbsolutePath();
        return new String[] {"--rom-path", files, "--bios-path", files};
    }
}
