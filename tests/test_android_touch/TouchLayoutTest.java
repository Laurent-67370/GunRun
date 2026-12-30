// The touch layout of the Android app (android/src/local/gunrun/TouchLayout.java), on a PC: run_touch_test.py.
package local.gunrun;

public class TouchLayoutTest {
    static int failed = 0;
    static void check(boolean ok, String what) { if (!ok) failed++; System.out.println((ok ? "ok   " : "FAIL ") + what); }

    public static void main(String[] args) {
        if (args.length == 2) { // (the default places on a screen, for a picture of them)
            TouchLayout t = new TouchLayout();
            t.fit(Integer.parseInt(args[0]), Integer.parseInt(args[1]));
            for (int i = 0; i < TouchLayout.LABELS.length; i++) System.out.println(TouchLayout.LABELS[i] + " " + t.x[i] + " " + t.y[i] + " " + t.r[i]);
            return;
        }
        int[][] screens = {{2400, 1080}, {3200, 1440}, {1920, 1080}, {2560, 1600}, {1600, 720}};
        for (int[] s : screens) {
            int w = s[0], h = s[1]; float u = Math.min(w, h);
            TouchLayout t = new TouchLayout();
            t.fit(w, h);
            boolean inside = true, apart = true, centres = true, clearOfGear = true;
            float gx = 0.06f * u, gy = 0.07f * u, gr = 0.045f * u;
            for (int i = 0; i < TouchLayout.LABELS.length; i++) {
                float x = t.x[i] * w, y = t.y[i] * h, r = t.r[i] * u;
                inside &= x - r >= 0 && x + r <= w && y - r >= 0 && y + r <= h;
                centres &= t.hit(x, y, w, h) == i;
                clearOfGear &= Math.hypot(x - gx, y - gy) > r + gr;
                for (int k = i + 1; k < TouchLayout.LABELS.length; k++)
                    apart &= Math.hypot(x - t.x[k] * w, y - t.y[k] * h) >= r + t.r[k] * u;
            }
            float side = (w - h * 400 / 224f) / 2; // (what the 16:9 picture leaves at each side)
            if (w * 9 >= h * 20) {
                boolean beside = true;
                for (int i = 3; i < TouchLayout.LABELS.length; i++) // (D, Coin, Start, Menu)
                    beside &= t.x[i] * w + t.r[i] * u <= side || t.x[i] * w - t.r[i] * u >= w - side;
                check(beside, "D, Coin, Start and Menu do not cover the 16:9 picture (" + w + "x" + h + ")");
            }
            String on = " (" + w + "x" + h + ")";
            check(inside, "every default button is whole on the screen" + on);
            check(apart, "no two default buttons overlap" + on);
            check(centres, "a button's centre hits that button" + on);
            check(Math.abs(t.y[0] - t.y[1]) * h < t.r[0] * u, "A and B lie side by side" + on);
            check(clearOfGear, "no button covers the settings wheel" + on);
            check(t.hit(0.25f * w, 0.6f * h, w, h) < 0, "the stick's side (left middle) hits no button" + on);
        }
        TouchLayout t = new TouchLayout();
        int w = 2400, h = 1080;
        t.move(0, -500, 99999, w, h);
        float r = t.r[0] * Math.min(w, h);
        check(Math.abs(t.x[0] * w - r) < 1 && Math.abs(t.y[0] * h - (h - r)) < 1, "a button dragged off the screen stays whole on it");
        float before = t.r[1];
        t.scale(1, 1.12f);
        check(Math.abs(t.r[1] - before * 1.12f) < 1e-5 && t.r[2] == new TouchLayout().r[2], "one chosen button grows alone");
        for (int i = 0; i < 50; i++) t.scale(-1, 1.12f);
        boolean capped = true;
        for (float x : t.r) capped &= x <= TouchLayout.MAX_R + 1e-6;
        check(capped && t.stick <= TouchLayout.MAX_R + 1e-6, "all of them grow, but no bigger than the cap");
        for (int i = 0; i < 50; i++) t.scale(-1, 1 / 1.12f);
        boolean floor = true;
        for (float x : t.r) floor &= x >= TouchLayout.MIN_R - 1e-6;
        check(floor, "and shrink no smaller than the floor");
        for (int i = 0; i < 20; i++) t.opacity(-0.1f);
        check(Math.abs(t.alpha - 0.1f) < 1e-5, "opacity stops at 10 %");
        t.vibrate = false;
        t.move(3, 1200, 500, w, h);
        TouchLayout back = TouchLayout.load(t.save());
        boolean same = back.alpha == Float.parseFloat(String.format(java.util.Locale.ROOT, "%.3f", t.alpha)) && !back.vibrate;
        for (int i = 0; i < TouchLayout.LABELS.length; i++)
            same &= Math.abs(back.x[i] - t.x[i]) < 1e-3 && Math.abs(back.y[i] - t.y[i]) < 1e-3 && Math.abs(back.r[i] - t.r[i]) < 1e-3;
        check(same, "save then load gives the same layout");
        TouchLayout def = new TouchLayout();
        for (String bad : new String[] {null, "", "2 1 2 3", "1 a b c", "1 0.5"}) {
            TouchLayout l = TouchLayout.load(bad);
            check(l.x[0] == def.x[0] && l.r[6] == def.r[6] && l.vibrate, "a broken saved line gives the default: " + bad);
        }
        System.out.println(failed == 0 ? "all passed" : failed + " FAILED");
        System.exit(failed == 0 ? 0 : 1);
    }
}
