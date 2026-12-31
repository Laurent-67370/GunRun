// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the game's own menu and what is over it. While it is open, the touch controls make room, and the
// fingers reach the menu itself. Android's Back opens it, then goes back in it.
package local.gunrun;

import android.view.KeyEvent;

final class GameMenu {
    static final int MESSAGE = 0x8000; // From the game (SDL's COMMAND_USER): 1 the menu opened, 0 it closed
    private static final int HOLD = 80; // ms: the games look at their keys once for each picture
    private final TouchPad pad;
    private final TouchPad.Keys keys;
    private boolean open;

    GameMenu(TouchPad pad, TouchPad.Keys keys) {
        this.pad = pad;
        this.keys = keys;
    }

    boolean told(int message, Object value) {
        if (message != MESSAGE || !(value instanceof Integer))
            return false;
        open = (Integer) value != 0;
        pad.show(!open);
        return true;
    }

    boolean back(KeyEvent event) {
        if (event.getKeyCode() != KeyEvent.KEYCODE_BACK)
            return false;
        if (event.getAction() == KeyEvent.ACTION_UP && !event.isCanceled()) {
            int key = open ? KeyEvent.KEYCODE_DEL : KeyEvent.KEYCODE_F1;
            keys.key(key, true);
            pad.postDelayed(() -> keys.key(key, false), HOLD);
        }
        return true;
    }
}
