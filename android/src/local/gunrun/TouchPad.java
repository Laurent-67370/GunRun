// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: the touch controls, drawn over the game. They are keys of the PC's default layout (games12/window.c,
// k_default_keys): arrows; Z, X, C, V for A, B, C, D; 1 Start, 3 Coin; F1 the menu. A finger on the left half that misses every
// button is a stick that follows where it first touched (eight directions).
// The small wheel at the top left opens the settings: drag a button to move it, tap one to choose it, then make it bigger or
// smaller (or all of them, with none chosen), change how opaque they are, turn the vibration on or off. Kept in the app's
// preferences (TouchLayout.save).
package local.gunrun;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.HapticFeedbackConstants;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;

import org.libsdl.app.SDLActivity;

public class TouchPad extends View {
    private static final int[] KEYS = {KeyEvent.KEYCODE_Z, KeyEvent.KEYCODE_X, KeyEvent.KEYCODE_C, KeyEvent.KEYCODE_V,
        KeyEvent.KEYCODE_3, KeyEvent.KEYCODE_1, KeyEvent.KEYCODE_F1};
    private static final int[] DIRS = {KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT};
    private static final int[] TOOLS = {R.string.smaller, R.string.bigger, R.string.fainter, R.string.stronger,
        R.string.vibration_on, R.string.defaults, R.string.done};
    private final SharedPreferences prefs;
    private TouchLayout layout;
    private final boolean[] down = new boolean[TouchLayout.LABELS.length];
    private final int[] finger = new int[TouchLayout.LABELS.length];
    private final boolean[] dir = new boolean[4];
    private int stickFinger = -1;
    private float stickX, stickY, knobX, knobY;
    // Settings: on or not, the chosen button (-1: all), the one being dragged and by which finger
    private boolean editing;
    private int chosen = -1, dragged = -1, dragFinger = -1;
    private final RectF[] tools = new RectF[TOOLS.length];
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG), line = new Paint(Paint.ANTI_ALIAS_FLAG), text = new Paint(Paint.ANTI_ALIAS_FLAG);

    public TouchPad(Context c) {
        super(c);
        prefs = c.getSharedPreferences("touch", Context.MODE_PRIVATE);
        layout = TouchLayout.load(prefs.getString("layout", null));
        java.util.Arrays.fill(finger, -1);
        line.setStyle(Paint.Style.STROKE);
        text.setTextAlign(Paint.Align.CENTER);
        for (int i = 0; i < tools.length; i++) tools[i] = new RectF();
        setHapticFeedbackEnabled(true);
    }

    private float unit() { return Math.min(getWidth(), getHeight()); }

    @Override
    protected void onSizeChanged(int w, int h, int ow, int oh) {
        if (layout.fresh) layout.fit(w, h); // (the default, placed for this screen)
    }

    // The wheel that opens the settings: always at the top left, out of the game's way
    private float gearX() { return 0.06f * unit(); }
    private float gearY() { return 0.07f * unit(); }
    private float gearR() { return 0.045f * unit(); }

    private static void key(int code, boolean on) {
        if (on) SDLActivity.onNativeKeyDown(code); else SDLActivity.onNativeKeyUp(code);
    }

    private void buzz() { if (layout.vibrate) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); }

    private void releaseAll() {
        for (int i = 0; i < down.length; i++) if (down[i]) { down[i] = false; finger[i] = -1; key(KEYS[i], false); }
        stickFinger = -1;
        stick(0, 0, false);
    }

    private void stick(float x, float y, boolean live) {
        boolean[] now = new boolean[4];
        if (live) {
            float dx = x - stickX, dy = y - stickY, dead = 0.04f * unit();
            now[0] = dy < -dead && Math.abs(dy) > 0.4f * Math.abs(dx);
            now[1] = dy > dead && Math.abs(dy) > 0.4f * Math.abs(dx);
            now[2] = dx < -dead && Math.abs(dx) > 0.4f * Math.abs(dy);
            now[3] = dx > dead && Math.abs(dx) > 0.4f * Math.abs(dy);
            knobX = x; knobY = y;
        }
        for (int i = 0; i < 4; i++)
            if (now[i] != dir[i]) { dir[i] = now[i]; key(DIRS[i], now[i]); }
    }

    private void save() { prefs.edit().putString("layout", layout.save()).apply(); }

    private void tool(int t) {
        switch (t) {
            case 0: layout.scale(chosen, 1 / 1.12f); break;
            case 1: layout.scale(chosen, 1.12f); break;
            case 2: layout.opacity(-0.1f); break;
            case 3: layout.opacity(0.1f); break;
            case 4: layout.vibrate = !layout.vibrate; break;
            case 5: layout.reset(); layout.fit(getWidth(), getHeight()); chosen = -1; break;
            case 6: editing = false; chosen = -1; save(); break;
        }
        buzz();
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        int a = e.getActionMasked(), idx = e.getActionIndex(), w = getWidth(), h = getHeight();
        boolean began = a == MotionEvent.ACTION_DOWN || a == MotionEvent.ACTION_POINTER_DOWN;
        boolean ended = a == MotionEvent.ACTION_UP || a == MotionEvent.ACTION_POINTER_UP || a == MotionEvent.ACTION_CANCEL;
        if (editing) {
            if (began) {
                float x = e.getX(idx), y = e.getY(idx);
                for (int t = 0; t < tools.length; t++)
                    if (tools[t].contains(x, y)) { tool(t); invalidate(); return true; }
                int b = layout.hit(x, y, w, h);
                chosen = b;
                if (b >= 0) { dragged = b; dragFinger = e.getPointerId(idx); buzz(); }
            } else if (a == MotionEvent.ACTION_MOVE && dragged >= 0) {
                for (int i = 0; i < e.getPointerCount(); i++)
                    if (e.getPointerId(i) == dragFinger) layout.move(dragged, e.getX(i), e.getY(i), w, h);
            } else if (ended) { dragged = -1; dragFinger = -1; }
            invalidate();
            return true;
        }
        if (began) {
            int id = e.getPointerId(idx);
            float x = e.getX(idx), y = e.getY(idx);
            float gx = x - gearX(), gy = y - gearY();
            if (gx * gx + gy * gy <= 1.6f * gearR() * gearR() * 1.6f) { releaseAll(); editing = true; chosen = -1; buzz(); invalidate(); return true; }
            int b = layout.hit(x, y, w, h);
            if (b >= 0 && !down[b]) { down[b] = true; finger[b] = id; key(KEYS[b], true); buzz(); }
            else if (b < 0 && x < w / 2f && stickFinger < 0) { stickFinger = id; stickX = knobX = x; stickY = knobY = y; }
        } else if (a == MotionEvent.ACTION_MOVE) {
            for (int i = 0; i < e.getPointerCount(); i++)
                if (e.getPointerId(i) == stickFinger) stick(e.getX(i), e.getY(i), true);
        } else if (ended) {
            boolean all = a == MotionEvent.ACTION_CANCEL || a == MotionEvent.ACTION_UP;
            int id = e.getPointerId(idx);
            for (int i = 0; i < down.length; i++)
                if (down[i] && (all || finger[i] == id)) { down[i] = false; finger[i] = -1; key(KEYS[i], false); }
            if (all || id == stickFinger) { stickFinger = -1; stick(0, 0, false); }
        }
        invalidate();
        return true;
    }

    @Override
    protected void onDraw(Canvas c) {
        int w = getWidth(), h = getHeight();
        float u = unit(), alpha = editing ? Math.max(layout.alpha, 0.6f) : layout.alpha;
        line.setStrokeWidth(Math.max(3, u / 160));
        for (int i = 0; i < TouchLayout.LABELS.length; i++) {
            float x = layout.x[i] * w, y = layout.y[i] * h, r = layout.r[i] * u;
            fill.setColor(down[i] ? Color.argb((int) (255 * Math.min(1, alpha + 0.3f)), 255, 196, 64) : Color.argb((int) (110 * alpha), 255, 255, 255));
            c.drawCircle(x, y, r, fill);
            line.setColor(editing && i == chosen ? Color.rgb(255, 196, 64) : Color.argb((int) (255 * alpha), 255, 255, 255));
            c.drawCircle(x, y, r, line);
            text.setTextSize(r * (TouchLayout.LABELS[i].length() > 1 ? 0.42f : 0.8f));
            text.setColor(Color.argb((int) (255 * Math.min(1, alpha + 0.2f)), 255, 255, 255));
            c.drawText(TouchLayout.LABELS[i], x, y + text.getTextSize() / 3, text);
        }
        if (stickFinger >= 0) {
            float r = layout.stick * u;
            fill.setColor(Color.argb((int) (80 * alpha), 255, 255, 255));
            c.drawCircle(stickX, stickY, r, fill);
            line.setColor(Color.argb((int) (255 * alpha), 255, 255, 255));
            c.drawCircle(stickX, stickY, r, line);
            fill.setColor(Color.argb((int) (200 * alpha), 255, 255, 255));
            c.drawCircle(knobX, knobY, r / 2.5f, fill);
        }
        // The wheel
        fill.setColor(Color.argb(editing ? 200 : 70, 255, 255, 255));
        c.drawCircle(gearX(), gearY(), gearR(), fill);
        text.setTextSize(gearR() * 1.2f);
        text.setColor(Color.argb(editing ? 255 : 160, 20, 18, 16));
        c.drawText("⚙", gearX(), gearY() + text.getTextSize() / 3, text);
        if (!editing) return;
        // The settings' bar, in the middle of the screen, and what to do
        float bw = 0.19f * u, bh = 0.09f * u, gap = 0.015f * u, total = TOOLS.length * bw + (TOOLS.length - 1) * gap;
        float left = (w - Math.min(total, w * 0.98f)) / 2f, scaleW = Math.min(1f, w * 0.98f / total), top = h * 0.40f;
        text.setTextSize(bh * 0.33f);
        for (int t = 0; t < TOOLS.length; t++) {
            float x0 = left + t * (bw + gap) * scaleW;
            tools[t].set(x0, top, x0 + bw * scaleW, top + bh);
            fill.setColor(t == TOOLS.length - 1 ? Color.argb(230, 178, 40, 22) : Color.argb(220, 40, 36, 30));
            c.drawRoundRect(tools[t], bh / 5, bh / 5, fill);
            String label = getContext().getString(t == 4 && !layout.vibrate ? R.string.vibration_off : TOOLS[t]);
            text.setColor(Color.WHITE);
            c.drawText(label, tools[t].centerX(), tools[t].centerY() + text.getTextSize() / 3, text);
        }
        text.setTextSize(0.035f * u);
        text.setColor(Color.WHITE);
        int percent = Math.round(layout.alpha * 100);
        String what = chosen >= 0 ? getContext().getString(R.string.chosen, TouchLayout.LABELS[chosen], percent)
            : getContext().getString(R.string.chosen_none, percent);
        c.drawText(getContext().getString(R.string.edit_help), w / 2f, top - 0.09f * u, text);
        c.drawText(what, w / 2f, top - 0.035f * u, text);
    }
}
