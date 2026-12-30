// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the game. SDL 2's activity loads libSDL2.so and the game's own
// library, lib<id>.so (games12/build.py, SLUG_TARGET=android), and calls the
// library's main with the arguments the PC launcher gives it (launcher/slug/go.cpp): the folder with the player's
// files. The saves and player.ini go into the app's own storage (SLUG_HOME, SLUG_SETTINGS). Over SDL's surface: the
// touch controls (TouchPad).
package local.gunrun;

import android.os.Bundle;
import android.system.Os;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

import org.libsdl.app.SDLActivity;

public class GameActivity extends SDLActivity {
    private Games.Game game = Games.ALL[0];

    @Override
    protected void onCreate(Bundle saved) {
        try {
            Games.Game g = Games.byId(
                new String(Files.readAllBytes(LauncherActivity.chosenFile(this).toPath()), StandardCharsets.UTF_8)
                    .trim());
            if (g != null)
                game = g;
        } catch (Exception e) {
            android.util.Log.e("GunRun", "chosen.txt", e);
        }
        File home = Games.home(LauncherActivity.gamesFolder(this), game);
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

    // The process ends with the game: the library's variables would otherwise still hold it when the next one starts
    @Override
    protected void onDestroy() {
        super.onDestroy(); // (waits for the game's own end, which writes its saves)
        System.exit(0);
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus)
            hideBars();
    }

    private void hideBars() {
        WindowInsetsController c = getWindow().getInsetsController();
        if (c == null)
            return;
        c.hide(WindowInsets.Type.systemBars());
        c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", game.id};
    }

    @Override
    protected String getMainFunction() {
        return "main";
    } // (window.c has SDL_MAIN_HANDLED: the game's own main)

    @Override
    protected String[] getArguments() {
        File games = LauncherActivity.gamesFolder(this);
        return new String[] {"--rom-path", Games.roms(games, game).getAbsolutePath(), "--bios-path",
            Games.bios(games).getAbsolutePath()};
    }
}
