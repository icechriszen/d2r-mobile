package com.xiaoboluo.d2r;

import android.app.Presentation;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.SurfaceTexture;
import android.view.Display;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.TextureView;
import android.view.View;
import android.view.ViewConfiguration;
import android.view.WindowManager;
import android.widget.FrameLayout;

/** The Activity owns the host. This window only lends it a Surface. */
final class GamePresentation extends Presentation implements TextureView.SurfaceTextureListener {
    private final DmActivity phone;
    private final TouchOverlay controls;
    private final FrameLayout root;
    private final TextureView video;
    private final View hud;
    private final DisplayTrackpad pointer = new DisplayTrackpad();
    private final Paint cursor = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final int slop;
    private Surface surface;
    private boolean visibleFrame, pressed;
    private long releaseNs;
    private static native void nativeReleaseSample(long micros);
    private long token;

    GamePresentation(DmActivity phone, Display display, TouchOverlay controls) {
        super(phone, display);
        this.phone = phone;
        this.controls = controls;
        slop = ViewConfiguration.get(phone).getScaledTouchSlop();
        root = new FrameLayout(getContext());
        root.setBackgroundColor(Color.BLACK);
        video = new TextureView(getContext());
        hud = new View(getContext()) {
            @Override protected void onDraw(Canvas c) {
                if (!visibleFrame || phone.surfaceWidth() == 0 || phone.surfaceHeight() == 0) return;
                c.save();
                c.scale(getWidth() / (float) phone.surfaceWidth(), getHeight() / (float) phone.surfaceHeight());
                phone.drawExternalThreats(c);
                if (!PadInput.isPadMode()) controls.drawGlasses(c, token != 0, pointer, cursor);
                c.restore();
            }
        };
        root.addView(video);
        root.addView(hud);
        root.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob) -> fitVideo());
        video.setSurfaceTextureListener(this);
        setContentView(root);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE |
                WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE | WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
    }
    private void fitVideo() {
        int w = phone.surfaceWidth(), h = phone.surfaceHeight();
        if (w <= 0 || h <= 0 || root.getWidth() == 0 || root.getHeight() == 0) return;
        float scale = Math.min(root.getWidth() / (float) w, root.getHeight() / (float) h);
        int outW = Math.max(1, Math.round(w * scale)), outH = Math.max(1, Math.round(h * scale));
        if (video.getLayoutParams().width == outW && video.getLayoutParams().height == outH) return;
        video.setLayoutParams(new FrameLayout.LayoutParams(outW, outH, Gravity.CENTER));
        hud.setLayoutParams(new FrameLayout.LayoutParams(outW, outH, Gravity.CENTER));
    }
    boolean ownsSurface() { return surface != null; }
    private final Runnable timeout = () -> phoneTimeout();
    private static native boolean nativeOutputFailed();
    private final Runnable checkOutput = new Runnable() {
        @Override public void run() {
            if (!phone.ownsPresentation(GamePresentation.this)) return;
            if (nativeOutputFailed()) phone.externalFailed(GamePresentation.this);
            else root.postDelayed(this, 250);
        }
    };
    private void phoneTimeout() { if (!visibleFrame) phone.externalFailed(this); }
    void armTimeout() { root.postDelayed(timeout, 8000); root.postDelayed(checkOutput, 250); }
    @Override public void onSurfaceTextureAvailable(SurfaceTexture texture, int width, int height) {
        if (!phone.ownsPresentation(this)) return;
        texture.setDefaultBufferSize(phone.surfaceWidth(), phone.surfaceHeight());
        surface = new Surface(texture);
        phone.routeToGlasses(this, surface);
    }
    @Override public void onSurfaceTextureSizeChanged(SurfaceTexture t, int w, int h) {}
    @Override public void onSurfaceTextureUpdated(SurfaceTexture texture) {
        if (!phone.ownsPresentation(this) || surface == null) return;
        if (BuildConfig.DEBUG && releaseNs != 0) {
            nativeReleaseSample((System.nanoTime()-releaseNs)/1000);
            releaseNs = 0;
        }
        if (!visibleFrame) {
            visibleFrame = true;
            root.removeCallbacks(timeout);
            phone.glassesFirstFrame(this);
        }
        syncPanel();
        hud.invalidate();
    }
    @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture texture) {
        if (phone.ownsPresentation(this)) phone.externalFailed(this);
        if (surface != null) { surface.release(); surface = null; }
        return true;
    }
    private void syncPanel() {
        long next = PadInput.isPadMode() ? 0 : controls.panelToken();
        if (next != token) {
            cancelGesture();
            token = next;
            controls.setGlassesPanel(next != 0);
        }
    }
    private void send(int phase) {
        if (BuildConfig.DEBUG && phase == 2) releaseNs = System.nanoTime();
        TouchOverlay.displayPointerEvent(token, phase, pointer.x, pointer.y);
    }
    private final Runnable hold = this::beginHold;
    private void beginHold() {
        if (phone.ownsPresentation(this) && pointer.stationary(controls.panelToken())
                && !PadInput.isPadMode()) { pressed = true; send(0); }
    }
    void cancelGesture() {
        root.removeCallbacks(hold);
        if (pressed) send(3);
        pressed = false;
        pointer.cancel();
        controls.pressDeck(DisplayDeck.NONE);
    }
    boolean touch(MotionEvent e) {
        if (!visibleFrame) return false;
        syncPanel();
        if (token == 0) return false;
        float x = e.getX(), y = e.getY();
        int action = e.getActionMasked();
        int hit = controls.hitDeck(x, y);
        if (action == MotionEvent.ACTION_DOWN) {
            cancelGesture();
            controls.pressDeck(hit);
            if (hit == DisplayDeck.PAD || hit == DisplayDeck.ACTION) {
                pointer.begin(x, y, token);
                root.postDelayed(hold, ViewConfiguration.getLongPressTimeout());
            }
        } else if (action == MotionEvent.ACTION_CANCEL || action == MotionEvent.ACTION_POINTER_DOWN) {
            cancelGesture();
        } else if (action == MotionEvent.ACTION_MOVE || action == MotionEvent.ACTION_UP) {
            int down = controls.deck.down;
            if (down == DisplayDeck.NONE) return true;
            if (down == DisplayDeck.PAD) {
                boolean changed = pointer.move(x, y, controls.getWidth(), controls.getHeight(), slop, token, controls.trackpadSpeed);
                if (changed) { root.removeCallbacks(hold); send(pressed ? 1 : 4); }
            } else if (hit != down) {
                cancelGesture();
                return true;
            }
            if (action == MotionEvent.ACTION_UP) {
                if (down == DisplayDeck.BACK) TouchOverlay.displayBack(token);
                else {
                    if (!pressed && pointer.stationary(token)) { send(0); pressed = true; }
                    if (pressed) send(2);
                }
                pressed = false;
                cancelGesture();
            }
        }
        hud.invalidate();
        return true;
    }
    void detach() {
        if (token != 0 && !pressed) send(3);
        root.removeCallbacks(timeout);
        root.removeCallbacks(checkOutput);
        cancelGesture();
        controls.setGlassesPanel(false);
        dismiss();
    }
}
