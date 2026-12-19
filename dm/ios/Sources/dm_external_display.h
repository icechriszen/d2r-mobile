#import <UIKit/UIKit.h>

static inline BOOL dm_external_enabled(void) {
#if TARGET_OS_IOS && !TARGET_OS_MACCATALYST && __IPHONE_OS_VERSION_MAX_ALLOWED >= 270000
    if (@available(iOS 27.0,*)) {
        return [[NSBundle.mainBundle objectForInfoDictionaryKey:@"DmExternalDisplayEnabled"] boolValue] ||
               [[NSBundle.mainBundle objectForInfoDictionaryKey:@"DmExternalDisplayProbe"] boolValue];
    }
#endif
    return NO;
}

// Register only after the primary controller has a window.
void dm_register_external_display(UIViewController *controller);
UIView *dm_display_probe_pad(CGRect frame);

#if DM_XREAL_GAME
// Only the game host links the external surface. The standalone
// diagnostic app has neither a game view nor a Metal presenter.
void dm_xr_prepare_launch(void);
BOOL dm_xr_game_available(void);
void dm_xr_output(UIView *output);
void dm_xr_disconnect(UIView *output);
#endif
