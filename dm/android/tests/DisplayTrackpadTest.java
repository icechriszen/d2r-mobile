package com.xiaoboluo.d2r;

public final class DisplayTrackpadTest {
    private static void check(boolean ok) { if (!ok) throw new AssertionError(); }
    public static void main(String[] args) {
        DisplayTrackpad scaled = new DisplayTrackpad();
        scaled.begin(10,10,1);
        check(!scaled.move(12,12,200,100,6,1,200) && scaled.stationary(1));
        check(scaled.move(60,35,200,100,6,1,50) && scaled.x==.625f && scaled.y==.625f);
        check(scaled.move(10,10,200,100,6,1,200) && scaled.x==.125f && scaled.y==.125f);
        DisplayTrackpad p = new DisplayTrackpad();
        p.begin(10, 10, 1);
        check(!p.move(12, 12, 200, 100, 6, 1) && p.stationary(1));
        check(p.x == .5f && p.y == .5f);
        check(p.move(60, 35, 200, 100, 6, 1));
        check(p.x == .75f && p.y == .75f && !p.stationary(1));
        check(p.move(10, 10, 200, 100, 6, 1) && !p.stationary(1));
        p.move(-400, 600, 200, 100, 6, 1);
        check(p.x == 0 && p.y == 1);
        p.begin(26, 30, 17);
        check(!p.move(26, 30, 200, 100, 6, 18) && !p.stationary(18));
        p.begin(26, 30, 18);
        p.cancel();
        check(!p.stationary(18) && !p.move(0, 0, 200, 100, 6, 18));
        p.begin(10, 10, 20);
        check(!p.move(11, 11, 0, 0, 6, 20) && !p.stationary(20));
        System.out.println("DisplayTrackpad PASS");
    }
}
