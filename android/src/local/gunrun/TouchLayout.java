// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: where the touch buttons are and how big, apart from drawing (TouchPad) so it can be checked on a PC
// (tools/android_touch_test.py). Places are fractions of the screen's width and height, sizes of its short side, so a layout
// fits another screen or the other way round. Kept as one line of text in the app's preferences.
package local.gunrun;

import java.util.Locale;

final class TouchLayout {
    static final String[] LABELS = {"A", "B", "C", "D", "COIN", "START", "MENU"};
    // The default. A shoot, B jump and C grenade lie in an arc around the right thumb, A and B side by side, so it can roll from one to
    // the other or press both: over a corner of the picture, but stacked beside it they were awkward to play with. What is not needed in
    // a fight lies in the black strips a 20:9 phone has beside the 16:9 picture (0.218 of the short side wide): D, which these games do
    // not use, and the menu at the top right, Coin and Start under the wheel at the left. Each: the edge it is measured from (0 right,
    // 1 left), the distance from it, the distance from the bottom (positive) or top (negative) edge, and the radius, all in short sides (fit)
    private static final float[][] DEFAULT = {
        {0, 0.130f, 0.200f, 0.120f}, {0, 0.395f, 0.140f, 0.115f}, {0, 0.215f, 0.450f, 0.105f}, {0, 0.11f, -0.225f, 0.055f},
        {1, 0.11f, -0.210f, 0.060f}, {1, 0.11f, -0.350f, 0.060f}, {0, 0.11f, -0.080f, 0.055f},
    };
    boolean fresh;            // the default, not yet placed on a screen
    static final float MIN_R = 0.04f, MAX_R = 0.25f;
    final float[] x = new float[LABELS.length], y = new float[LABELS.length], r = new float[LABELS.length];
    float alpha = 0.45f;      // how opaque the buttons are, 0.1 .. 1
    float stick = 0.16f;      // the stick's radius, a fraction of the short side
    boolean vibrate = true;

    TouchLayout() { reset(); }

    void reset() {
        fit(2400, 1080); // (a 20:9 phone, until the screen is known)
        alpha = 0.45f; stick = 0.16f; vibrate = true; fresh = true;
    }

    // The default places for a w x h screen
    void fit(int w, int h) {
        float u = Math.min(w, h);
        for (int i = 0; i < LABELS.length; i++) {
            float[] d = DEFAULT[i];
            float px = d[0] == 0 ? w - d[1] * u : d[1] * u, py = d[2] > 0 ? h - d[2] * u : -d[2] * u;
            x[i] = px / w; y[i] = py / h; r[i] = d[3];
        }
        fresh = false;
    }

    // The button under a point of a w x h screen, or -1: the nearest whose circle, a little enlarged, holds it
    int hit(float px, float py, int w, int h) {
        float s = Math.min(w, h), best = Float.MAX_VALUE; int found = -1;
        for (int i = 0; i < LABELS.length; i++) {
            float dx = px - x[i] * w, dy = py - y[i] * h, d = dx * dx + dy * dy, reach = 1.25f * r[i] * s;
            if (d <= reach * reach && d < best) { best = d; found = i; }
        }
        return found;
    }

    // A button moved to a point, kept whole on the screen
    void move(int i, float px, float py, int w, int h) {
        float s = Math.min(w, h), rx = r[i] * s / w, ry = r[i] * s / h;
        x[i] = clamp(px / w, rx, 1 - rx);
        y[i] = clamp(py / h, ry, 1 - ry);
    }

    // One button (i >= 0) or all of them and the stick (i < 0) made bigger or smaller by a factor
    void scale(int i, float by) {
        for (int k = 0; k < LABELS.length; k++)
            if (i < 0 || k == i) r[k] = clamp(r[k] * by, MIN_R, MAX_R);
        if (i < 0) stick = clamp(stick * by, MIN_R * 2, MAX_R);
    }

    void opacity(float by) { alpha = clamp(alpha + by, 0.1f, 1f); }

    static float clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

    String save() {
        StringBuilder b = new StringBuilder("1");
        for (int i = 0; i < LABELS.length; i++) b.append(String.format(Locale.ROOT, " %.4f %.4f %.4f", x[i], y[i], r[i]));
        b.append(String.format(Locale.ROOT, " %.3f %.4f %d", alpha, stick, vibrate ? 1 : 0));
        return b.toString();
    }

    // What save() wrote; anything else (an older or broken line) leaves the default
    static TouchLayout load(String line) {
        TouchLayout t = new TouchLayout();
        if (line == null) return t;
        String[] p = line.trim().split("\\s+");
        if (p.length != 1 + 3 * LABELS.length + 3 || !p[0].equals("1")) return t;
        try {
            TouchLayout n = new TouchLayout();
            for (int i = 0; i < LABELS.length; i++) {
                n.x[i] = clamp(Float.parseFloat(p[1 + 3 * i]), 0, 1);
                n.y[i] = clamp(Float.parseFloat(p[2 + 3 * i]), 0, 1);
                n.r[i] = clamp(Float.parseFloat(p[3 + 3 * i]), MIN_R, MAX_R);
            }
            int k = 1 + 3 * LABELS.length;
            n.alpha = clamp(Float.parseFloat(p[k]), 0.1f, 1f);
            n.stick = clamp(Float.parseFloat(p[k + 1]), MIN_R * 2, MAX_R);
            n.vibrate = !p[k + 2].equals("0");
            n.fresh = false;
            return n;
        } catch (NumberFormatException e) {
            return t;
        }
    }
}
