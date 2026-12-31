// SPDX-License-Identifier: GPL-3.0-only
// GunRun for Android: one game on the first screen, or the card that adds files. It shows a picture of the player's own
// last game (GameScreen.takePictures); before there is one, the game's number on a color of its own.
package local.gunrun;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.text.TextPaint;
import android.text.TextUtils;
import android.view.MotionEvent;
import android.view.View;

final class GameCard extends View {
    static final int GOLD = Color.rgb(255, 196, 64);
    private static final int DARK = Color.rgb(20, 18, 16);
    private final float dp;
    private final String title;
    private final String sign; // Large, where there is no picture: 1, 2, X ... or +
    private final int color;
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final TextPaint text = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    private final Path shape = new Path();
    private final RectF edge = new RectF();
    private final Matrix place = new Matrix();
    private Bitmap picture;
    private String line = "";
    private String tag;
    private boolean ready = true;

    GameCard(Context context, String title, String sign, int color) {
        super(context);
        this.title = title;
        this.sign = sign;
        this.color = color;
        dp = getResources().getDisplayMetrics().density;
        setFocusable(true);
        setClickable(true);
        setDefaultFocusHighlightEnabled(false); // The edge shows it
        setMinimumHeight(Math.round(112 * dp));
    }

    // line: under the title. tag: a gold label in the corner, or null. Not ready: its files are not there yet
    void show(String line, String tag, boolean ready) {
        this.line = line;
        this.tag = tag;
        this.ready = ready;
        setContentDescription(title + ". " + (tag == null ? "" : tag + ". ") + line);
        invalidate();
    }

    void setPicture(Bitmap picture) {
        this.picture = picture;
        invalidate();
    }

    @Override
    protected void onFocusChanged(boolean gained, int direction, android.graphics.Rect from) {
        super.onFocusChanged(gained, direction, from);
        grow(gained ? 1.03f : 1);
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN && isEnabled())
            grow(0.96f);
        else if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL)
            grow(1);
        return super.onTouchEvent(event);
    }

    private void grow(float size) {
        animate().scaleX(size).scaleY(size).setDuration(120);
    }

    @Override
    protected void onDraw(Canvas canvas) {
        float width = getWidth(), height = getHeight(), round = 14 * dp;
        edge.set(0, 0, width, height);
        shape.reset();
        shape.addRoundRect(edge, round, round, Path.Direction.CW);
        canvas.save();
        canvas.clipPath(shape);
        if (picture != null && ready)
            drawPicture(canvas, width, height);
        else
            drawSign(canvas, width, height);
        drawWords(canvas, width, height);
        canvas.restore();
        boolean marked = isFocused() || tag != null;
        float stroke = (marked ? 2.5f : 1) * dp;
        fill.setShader(null);
        fill.setStyle(Paint.Style.STROKE);
        fill.setStrokeWidth(stroke);
        fill.setColor(isFocused() ? Color.WHITE : marked ? GOLD : Color.argb(50, 255, 255, 255));
        edge.inset(stroke / 2, stroke / 2);
        canvas.drawRoundRect(edge, round, round, fill);
        fill.setStyle(Paint.Style.FILL);
    }

    private void drawPicture(Canvas canvas, float width, float height) {
        float scale = Math.max(width / picture.getWidth(), height / picture.getHeight());
        place.setScale(scale, scale);
        place.postTranslate((width - picture.getWidth() * scale) / 2, (height - picture.getHeight() * scale) / 2);
        fill.setShader(null);
        fill.setColor(Color.WHITE);
        canvas.drawBitmap(picture, place, fill);
    }

    private void drawSign(Canvas canvas, float width, float height) {
        int from = ready ? color : Color.rgb(58, 56, 54);
        fill.setColor(Color.WHITE);
        fill.setShader(new LinearGradient(0, 0, width, height, from, DARK, Shader.TileMode.CLAMP));
        canvas.drawRect(0, 0, width, height, fill);
        text.setTypeface(Typeface.create("sans-serif-black", Typeface.NORMAL));
        text.setTextAlign(Paint.Align.RIGHT);
        text.setTextSize(height * 0.78f);
        text.setColor(Color.argb(ready ? 90 : 40, 255, 255, 255));
        text.clearShadowLayer();
        canvas.drawText(sign, width - 14 * dp, height * 0.70f, text);
        text.setTextAlign(Paint.Align.LEFT);
    }

    private void drawWords(Canvas canvas, float width, float height) {
        float dp = this.dp * Math.max(1, Math.min(1.6f, height / (170 * this.dp))); // Larger words on a tablet
        float left = 12 * dp, room = width - 2 * left;
        fill.setColor(Color.WHITE);
        fill.setShader(new LinearGradient(
            0, height * 0.35f, 0, height, Color.TRANSPARENT, Color.argb(225, 0, 0, 0), Shader.TileMode.CLAMP));
        canvas.drawRect(0, height * 0.35f, width, height, fill);
        text.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        text.setTextSize(17 * dp);
        text.setColor(ready ? Color.WHITE : Color.rgb(190, 186, 180));
        canvas.drawText(fit(title, room), left, height - 28 * dp, text);
        text.setTypeface(Typeface.DEFAULT);
        text.setTextSize(12.5f * dp);
        text.setColor(ready ? Color.rgb(215, 212, 206) : GOLD);
        canvas.drawText(fit(line, room), left, height - 11 * dp, text);
        if (tag == null)
            return;
        text.setTypeface(Typeface.DEFAULT_BOLD);
        text.setTextSize(11.5f * dp);
        String label = fit(tag, room - 16 * dp);
        fill.setShader(null);
        fill.setColor(GOLD);
        edge.set(10 * dp, 10 * dp, 26 * dp + text.measureText(label), 31 * dp);
        canvas.drawRoundRect(edge, 11 * dp, 11 * dp, fill);
        text.setColor(DARK);
        canvas.drawText(label, 18 * dp, 24.5f * dp, text);
        edge.set(0, 0, width, height);
    }

    private String fit(String words, float room) {
        return TextUtils.ellipsize(words, text, room, TextUtils.TruncateAt.END).toString();
    }
}
