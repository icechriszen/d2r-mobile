package com.xiaoboluo.d2r;

/** Layout follows output, never the presence of a controller. */
final class GrowthDisplayPolicy {
    private GrowthDisplayPolicy() {}
    static boolean external(boolean onSecondaryDisplay, boolean hasTouchscreen,
                            boolean hasActivePresentationSink) {
        return onSecondaryDisplay || !hasTouchscreen || hasActivePresentationSink;
    }
    static boolean presentationSink(boolean secondary, boolean active,
                                    boolean presentation, boolean hasProductInfo) {
        // Exclude inactive built-in panels and capture-only virtual displays.
        // Product information can be absent on older/unsupported display drivers;
        // in that case only a window actually on the secondary display opts in.
        return secondary && active && presentation && hasProductInfo;
    }
}
