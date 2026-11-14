package com.xiaoboluo.d2r;
public class GrowthDisplayPolicyTest {
    public static void main(String[] args) {
        boolean hdmi = GrowthDisplayPolicy.presentationSink(true, true, true, true);
        if (!hdmi || !GrowthDisplayPolicy.external(false, true, hdmi)) throw new AssertionError("mirrored HDMI");
        if (GrowthDisplayPolicy.presentationSink(true, false, true, true)) throw new AssertionError("inactive internal panel");
        if (GrowthDisplayPolicy.presentationSink(true, true, true, false)) throw new AssertionError("capture-only display");
        if (GrowthDisplayPolicy.presentationSink(false, true, true, true)) throw new AssertionError("default panel");
        if (GrowthDisplayPolicy.presentationSink(true, true, false, true)) throw new AssertionError("non-presentation");
        if (GrowthDisplayPolicy.external(false, true, false)) throw new AssertionError("handheld");
        if (!GrowthDisplayPolicy.external(false, false, false)) throw new AssertionError("TV");
        if (!GrowthDisplayPolicy.external(true, true, false)) throw new AssertionError("secondary window");
        System.out.println("PASS: mirrored HDMI, inactive/capture displays, handheld, TV and secondary window");
    }
}
