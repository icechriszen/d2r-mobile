package com.xiaoboluo.d2r;

/** One relative cursor per external session. Swiping or cancelling never clicks. */
final class DisplayTrackpad {
    float x = .5f, y = .5f;
    private float startX, startY, lastX, lastY;
    private long panel;
    private boolean moved;
    void begin(float fx, float fy, long token) {
        panel = token;
        moved = false;
        startX = lastX = fx;
        startY = lastY = fy;
    }
    boolean move(float fx, float fy, int width, int height, int slop, long token) {
        return move(fx, fy, width, height, slop, token, 100);
    }
    boolean move(float fx, float fy, int width, int height, int slop, long token, int percent) {
        float speed = percent / 100f;
        if (panel == 0 || panel != token || width <= 0 || height <= 0) {
            cancel();
            return false;
        }
        if (!moved && Math.hypot(fx - startX, fy - startY) <= slop) return false;
        moved = true;
        x = Math.max(0, Math.min(1, x + (fx - lastX) * speed / width));
        y = Math.max(0, Math.min(1, y + (fy - lastY) * speed / height));
        lastX = fx;
        lastY = fy;
        return true;
    }
    boolean stationary(long token) { return panel != 0 && token == panel && !moved; }
    void cancel() { panel = 0; }
}
