// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: Metal Slug 1, 2 and X. SDL 2's activity loads libSDL2.so and the game's own library, lib<id>.so
// (games12/build.py, SLUG_TARGET=android), and calls its main with the folders of the player's files. The saves and
// player.ini go into the app's own storage (SLUG_HOME, SLUG_SETTINGS). Over SDL's surface: the touch controls.
package local.gunrun;

import android.os.Bundle;

import java.io.File;

import org.libsdl.app.SDLActivity;

public class GameActivity extends SDLActivity {
    private Games.Game game;

    @Override
    protected void onCreate(Bundle saved) {
        game = GameScreen.chosen(this);
        File home = Games.home(LauncherActivity.gamesFolder(this), game);
        home.mkdirs();
        GameScreen.variable("SLUG_HOME", home.getPath());
        GameScreen.variable("SLUG_SETTINGS", new File(home, "player.ini").getPath());
        super.onCreate(saved);
        GameScreen.addControls(this, mLayout, (code, down) -> {
            if (down)
                SDLActivity.onNativeKeyDown(code);
            else
                SDLActivity.onNativeKeyUp(code);
        });
        GameScreen.hideBars(this);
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
            GameScreen.hideBars(this);
    }

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", game.id};
    }

    // window.c has SDL_MAIN_HANDLED: the game's own main
    @Override
    protected String getMainFunction() {
        return "main";
    }

    @Override
    protected String[] getArguments() {
        File games = LauncherActivity.gamesFolder(this);
        return new String[] {
            "--rom-path", Games.roms(games, game).getPath(), "--bios-path", Games.bios(games).getPath()};
    }
}
