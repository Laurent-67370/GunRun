// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the touch controls, drawn over the game. They are keys of the PC's default layout (games12/window.c,
// k_default_keys): arrows; Z, X, C, V for A, B, C, D; 1 Start, 3 Coin; F1 the menu. A finger on the left half is a stick that
// follows where it first touched (eight directions); the buttons are circles on the right and along the top.
package local.gunrun;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;

import org.libsdl.app.SDLActivity;

public class TouchPad extends View {
    private static final class Button {
        final String label; final int key; float x, y, r; boolean down; int finger = -1;
        Button(String label, int key) { this.label = label; this.key = key; }
    }
    private final Button[] buttons = {
        new Button("A", KeyEvent.KEYCODE_Z), new Button("B", KeyEvent.KEYCODE_X), new Button("C", KeyEvent.KEYCODE_C),
        new Button("D", KeyEvent.KEYCODE_V), new Button("COIN", KeyEvent.KEYCODE_3), new Button("START", KeyEvent.KEYCODE_1),
        new Button("MENU", KeyEvent.KEYCODE_F1),
    };
    private static final int[] DIRS = {KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT};
    private final boolean[] dir = new boolean[4];
    private int stickFinger = -1;
    private float stickX, stickY, knobX, knobY;
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), line = new Paint(Paint.ANTI_ALIAS_FLAG), text = new Paint(Paint.ANTI_ALIAS_FLAG);

    public TouchPad(Context c) {
        super(c);
        line.setStyle(Paint.Style.STROKE);
        line.setStrokeWidth(4);
        line.setColor(Color.argb(150, 255, 255, 255));
        text.setColor(Color.argb(200, 255, 255, 255));
        text.setTextAlign(Paint.Align.CENTER);
    }

    @Override
    protected void onSizeChanged(int w, int h, int ow, int oh) {
        float u = Math.min(w, h) / 10f; // (a tenth of the short side)
        place(0, w - 1.4f * u, h - 1.3f * u, 0.95f * u);  // A: shoot
        place(1, w - 3.4f * u, h - 1.0f * u, 0.95f * u);  // B: jump
        place(2, w - 2.0f * u, h - 3.3f * u, 0.85f * u);  // C: grenade
        place(3, w - 4.0f * u, h - 3.0f * u, 0.7f * u);   // D
        place(4, w / 2f - 1.6f * u, 0.8f * u, 0.6f * u);  // Coin
        place(5, w / 2f + 1.6f * u, 0.8f * u, 0.6f * u);  // Start
        place(6, w - 1.0f * u, 0.8f * u, 0.55f * u);      // Menu
        text.setTextSize(0.42f * u);
    }

    private void place(int i, float x, float y, float r) { buttons[i].x = x; buttons[i].y = y; buttons[i].r = r; }

    private static void key(int code, boolean down) {
        if (down) SDLActivity.onNativeKeyDown(code); else SDLActivity.onNativeKeyUp(code);
    }

    private Button hit(float x, float y) {
        Button best = null; float bestD = Float.MAX_VALUE;
        for (Button b : buttons) {
            float d = (x - b.x) * (x - b.x) + (y - b.y) * (y - b.y);
            if (d < 1.6f * b.r * 1.6f * b.r && d < bestD) { best = b; bestD = d; }
        }
        return best;
    }

    private void stick(float x, float y, boolean live) {
        boolean[] now = new boolean[4];
        if (live) {
            float dx = x - stickX, dy = y - stickY, dead = Math.min(getWidth(), getHeight()) / 28f;
            now[0] = dy < -dead && Math.abs(dy) > 0.4f * Math.abs(dx);
            now[1] = dy > dead && Math.abs(dy) > 0.4f * Math.abs(dx);
            now[2] = dx < -dead && Math.abs(dx) > 0.4f * Math.abs(dy);
            now[3] = dx > dead && Math.abs(dx) > 0.4f * Math.abs(dy);
            knobX = x; knobY = y;
        }
        for (int i = 0; i < 4; i++)
            if (now[i] != dir[i]) { dir[i] = now[i]; key(DIRS[i], now[i]); }
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        int a = e.getActionMasked(), idx = e.getActionIndex();
        switch (a) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                int id = e.getPointerId(idx);
                float x = e.getX(idx), y = e.getY(idx);
                Button b = hit(x, y);
                if (b != null && !b.down) { b.down = true; b.finger = id; key(b.key, true); }
                else if (b == null && x < getWidth() / 2f && stickFinger < 0) { stickFinger = id; stickX = knobX = x; stickY = knobY = y; }
                break;
            }
            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < e.getPointerCount(); i++)
                    if (e.getPointerId(i) == stickFinger) stick(e.getX(i), e.getY(i), true);
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
            case MotionEvent.ACTION_CANCEL: {
                boolean all = a == MotionEvent.ACTION_CANCEL || a == MotionEvent.ACTION_UP;
                int id = e.getPointerId(idx);
                for (Button b : buttons)
                    if (b.down && (all || b.finger == id)) { b.down = false; b.finger = -1; key(b.key, false); }
                if (all || id == stickFinger) { stickFinger = -1; stick(0, 0, false); }
                break;
            }
        }
        invalidate();
        return true;
    }

    @Override
    protected void onDraw(Canvas c) {
        for (Button b : buttons) {
            fill.setColor(b.down ? Color.argb(120, 255, 196, 64) : Color.argb(50, 255, 255, 255));
            c.drawCircle(b.x, b.y, b.r, fill);
            c.drawCircle(b.x, b.y, b.r, line);
            c.drawText(b.label, b.x, b.y + text.getTextSize() / 3, text);
        }
        if (stickFinger >= 0) {
            float r = Math.min(getWidth(), getHeight()) / 7f;
            fill.setColor(Color.argb(40, 255, 255, 255));
            c.drawCircle(stickX, stickY, r, fill);
            c.drawCircle(stickX, stickY, r, line);
            fill.setColor(Color.argb(110, 255, 255, 255));
            c.drawCircle(knobX, knobY, r / 2.5f, fill);
        }
    }
}
