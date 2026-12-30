package com.hodareborn.client;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import java.io.ByteArrayOutputStream;
import java.nio.ByteBuffer;
import java.util.Locale;

final class GlyphPainter {
    private static final int GLYPH_FIELDS = 6;

    private GlyphPainter() {
    }

    static byte[] paint(int[] codepoints, int emPixels, String language, int[] glyphs) {
        Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        paint.setTextSize(emPixels);
        paint.setTextLocale(Locale.forLanguageTag(language));
        ByteArrayOutputStream coverage = new ByteArrayOutputStream();
        for (int i = 0; i < codepoints.length; i++) {
            String text = new String(Character.toChars(codepoints[i]));
            Rect ink = new Rect();
            paint.getTextBounds(text, 0, text.length(), ink);
            int width = Math.max(ink.width(), 1);
            int height = Math.max(ink.height(), 1);
            int[] glyph = {
                coverage.size(), width, height, ink.left, -ink.top, Math.round(paint.measureText(text)),
            };
            System.arraycopy(glyph, 0, glyphs, i * GLYPH_FIELDS, GLYPH_FIELDS);
            byte[] pixels = paintOne(paint, text, ink, width, height);
            coverage.write(pixels, 0, pixels.length);
        }
        return coverage.toByteArray();
    }

    private static byte[] paintOne(Paint paint, String text, Rect ink, int width, int height) {
        Bitmap bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ALPHA_8);
        new Canvas(bitmap).drawText(text, -ink.left, -ink.top, paint);
        byte[] padded = new byte[bitmap.getByteCount()];
        bitmap.copyPixelsToBuffer(ByteBuffer.wrap(padded));
        int stride = bitmap.getRowBytes();
        bitmap.recycle();
        byte[] pixels = new byte[width * height];
        for (int row = 0; row < height; row++) System.arraycopy(padded, row * stride, pixels, row * width, width);
        return pixels;
    }
}
