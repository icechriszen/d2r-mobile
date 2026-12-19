package com.xiaoboluo.d2r;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;

/** The local controller is drawn in window pixels, independent of the game viewport. */
final class DisplayDeck {
    static final int NONE = -1, PAD = 0, ACTION = 1, BACK = 2;
    private final RectF[] rect = {new RectF(), new RectF(), new RectF()};
    private final Paint brush = new Paint(Paint.ANTI_ALIAS_FLAG);
    private float unit;
    int down = NONE;

    void layout(int width, int height, float left, float right, float bottom) {
        float w = width - left - right, h = height - bottom;
        unit = Math.min(h, w * .6f);
        float margin = unit * .065f, split = left + .71f*w;
        rect[PAD].set(left + margin, margin, split - margin*.45f, h - margin);
        rect[ACTION].set(split + margin*.45f, h*.5f-unit*.265f, left+w-margin, h*.5f-unit*.035f);
        rect[BACK].set(rect[ACTION].left, h*.5f+unit*.035f, rect[ACTION].right, h*.5f+unit*.265f);
    }
    int hit(float x, float y) {
        for (int i=0; i<rect.length; ++i) if (rect[i].contains(x,y)) return i;
        return NONE;
    }
    void draw(Canvas c, String action, String back) {
        for (int i=0; i<rect.length; ++i) {
            RectF r=rect[i];
            boolean active=down==i, primary=i==ACTION;
            float rad=unit*(i==PAD?.06f:.044f);
            brush.setStyle(Paint.Style.FILL);
            brush.setColor(active?0xff423521:primary?0xff241e16:0xff161719);
            c.drawRoundRect(r,rad,rad,brush);
            brush.setStyle(Paint.Style.STROKE);
            brush.setStrokeWidth(unit*.004f);
            brush.setColor(active?0xffffe9a7:primary?0xffc6a166:0xff505156);
            c.drawRoundRect(r,rad,rad,brush);
            if (i==PAD) {
                c.save();
                c.translate(r.centerX(),r.centerY());
                brush.setColor(active?0xffffdb98:0xff83858b);
                c.drawCircle(0,0,unit*.075f,brush);
                c.drawCircle(0,0,unit*.029f,brush);
                for(int k=0;k<4;++k) {
                    float a=unit*.024f, y=-(k%2==0?r.height():r.width())*.5f+unit*.055f;
                    c.drawLine(-a,y+a,0,y,brush);
                    c.drawLine(a,y+a,0,y,brush);
                    c.rotate(90);
                }
                c.restore();
            } else {
                String label=primary?action:back;
                brush.setStyle(Paint.Style.FILL);
                brush.setTextAlign(Paint.Align.CENTER);
                brush.setTextSize(unit*.068f);
                float max=r.width()*.78f, size=brush.measureText(label);
                if (size>max) brush.setTextSize(brush.getTextSize()*max/size);
                brush.setColor(primary?0xffffe6b4:0xffe0e0e0);
                c.drawText(label,r.centerX(),r.centerY()-(brush.ascent()+brush.descent())*.5f,brush);
            }
        }
    }
}
