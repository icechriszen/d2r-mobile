#import "dm_external_display.h"
#import <objc/runtime.h>
#import <os/log.h>
#import "dm_display_pointer.h"

// The probe uses the same normalized cursor when a display is resized. All events
// originate on UIKit's main thread. No gameplay commands are sent by the probe.
static __weak UIView *probeOutput;
static __weak UIView *probeCursor;
static __weak UILabel *probeLabel;

@interface DmDisplayProbePad : UIView
@end
@implementation DmDisplayProbePad {
    DmDisplayPointer _pointer;
    __weak UITouch *_finger;
    __weak UIView *_gestureOutput;
    NSUInteger _clicks;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        _pointer.cursor = (DmDisplayPoint){0.5, 0.5};
        self.backgroundColor = UIColor.blackColor;
        UILabel *label = [[UILabel alloc] initWithFrame:self.bounds];
        label.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        label.text = @"iPhone  •  Trackpad";
        label.textAlignment = NSTextAlignmentCenter;
        label.textColor = UIColor.whiteColor;
        [self addSubview:label];
    }
    return self;
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (_finger || !probeOutput.window) return;
    if (_gestureOutput != probeOutput) {
        _pointer.cursor = (DmDisplayPoint){0.5, 0.5};
        _gestureOutput = probeOutput;
    }
    _finger = touches.anyObject;
    CGPoint location = [_finger locationInView:self];
    dm_pointer_begin(&_pointer, (DmDisplayPoint){location.x, location.y});
}

- (void)moveFinger:(UITouch *)finger {
    CGPoint p = [finger locationInView:self];
    dm_pointer_move(&_pointer, (DmDisplayPoint){p.x, p.y},
                    self.bounds.size.width, self.bounds.size.height);
    CGRect b = probeOutput.bounds;
    probeCursor.center = CGPointMake(_pointer.cursor.x * b.size.width,
                                     _pointer.cursor.y * b.size.height);
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (_finger && [touches containsObject:_finger] && _gestureOutput == probeOutput)
        [self moveFinger:_finger];
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (!_finger || ![touches containsObject:_finger]) return;
    BOOL detached = !probeOutput.window || probeOutput != _gestureOutput;
    if (!detached) [self moveFinger:_finger];
    if (dm_pointer_end(&_pointer, detached))
        probeLabel.text = [NSString stringWithFormat:@"D2R  •  EXTERNAL DISPLAY  •  %lu",
                           (unsigned long)++_clicks];
    _finger = nil;
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    dm_pointer_end(&_pointer, true);
    _finger = nil;
}
@end

UIView *dm_display_probe_pad(CGRect frame) {
    return [[DmDisplayProbePad alloc] initWithFrame:frame];
}


#if TARGET_OS_IOS && !TARGET_OS_MACCATALYST && __IPHONE_OS_VERSION_MAX_ALLOWED >= 270000

@interface DmExternalController : UIViewController
@end
@implementation DmExternalController
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
#if DM_XREAL_GAME
    if (self.view.window && dm_xr_game_available()) dm_xr_output(self.view);
#endif
}
@end
@interface DmExternalDisplayDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@end

@implementation DmExternalDisplayDelegate
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
      options:(UISceneConnectionOptions *)options {
    if (![session.role isEqualToString:UIWindowSceneSessionRoleExternalDisplayNonInteractive] ||
        ![scene isKindOfClass:UIWindowScene.class]) return;

    UIWindowScene *external = (UIWindowScene *)scene;
    UIWindow *window = [[UIWindow alloc] initWithWindowScene:external];
    UIViewController *output = [DmExternalController new];
#if DM_XREAL_GAME
    if (dm_xr_game_available()) {
        output.view.backgroundColor = UIColor.blackColor;
        window.rootViewController = output;
        window.userInteractionEnabled = NO;
        self.window = window;
        window.hidden = NO;
        dm_xr_output(output.view);
        return;
    }
#endif
    output.view.backgroundColor = [UIColor colorWithRed:0.03 green:0.12 blue:0.24 alpha:1];
    UILabel *label = [UILabel new];
    label.text = @"D2R  •  EXTERNAL DISPLAY";
    label.font = [UIFont boldSystemFontOfSize:36];
    label.textColor = UIColor.whiteColor;
    label.textAlignment = NSTextAlignmentCenter;
    label.adjustsFontSizeToFitWidth = YES;
    label.frame = output.view.bounds;
    label.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [output.view addSubview:label];
    UIView *cursor = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 16, 16)];
    cursor.backgroundColor = UIColor.systemYellowColor;
    cursor.layer.cornerRadius = 8;
    cursor.center = CGPointMake(CGRectGetMidX(output.view.bounds), CGRectGetMidY(output.view.bounds));
    cursor.autoresizingMask = UIViewAutoresizingFlexibleTopMargin | UIViewAutoresizingFlexibleBottomMargin |
                              UIViewAutoresizingFlexibleLeftMargin | UIViewAutoresizingFlexibleRightMargin;
    [output.view addSubview:cursor];
    probeOutput = output.view;
    probeCursor = cursor;
    probeLabel = label;
    window.rootViewController = output;
    window.userInteractionEnabled = NO;
    self.window = window;
    window.hidden = NO;
    [UIView animateWithDuration:1.0 delay:0
                        options:UIViewAnimationOptionAutoreverse | UIViewAnimationOptionRepeat
                     animations:^{ label.alpha = 0.45; } completion:nil];
    os_log(OS_LOG_DEFAULT, "D2R external connected, %{public}.0f x %{public}.0f points",
           external.coordinateSpace.bounds.size.width, external.coordinateSpace.bounds.size.height);
}

- (void)sceneDidDisconnect:(UIScene *)scene {
    if (self.window.windowScene != scene) return;
#if DM_XREAL_GAME
    dm_xr_disconnect(self.window.rootViewController.viewIfLoaded);
#endif
    self.window.hidden = YES;
    self.window = nil;
    os_log(OS_LOG_DEFAULT, "D2R external disconnected");
}
@end

static char registrationKey;
#endif

void dm_register_external_display(UIViewController *controller) {
#if TARGET_OS_IOS && !TARGET_OS_MACCATALYST && __IPHONE_OS_VERSION_MAX_ALLOWED >= 270000
    if (@available(iOS 27.0, *)) {
        UIWindowScene *scene = controller.viewIfLoaded.window.windowScene;
        if (![scene.session.role isEqualToString:UIWindowSceneSessionRoleApplication] ||
            scene.traitCollection.userInterfaceIdiom != UIUserInterfaceIdiomPhone ||
            !dm_external_enabled() ||
            objc_getAssociatedObject(controller, &registrationKey)) return;
        UISceneConfiguration *config = [[UISceneConfiguration alloc]
            initWithName:@"D2R External" sessionRole:UIWindowSceneSessionRoleExternalDisplayNonInteractive];
        config.sceneClass = UIWindowScene.class;
        config.delegateClass = DmExternalDisplayDelegate.class;
        UISceneAccessory *accessory = [UISceneAccessory externalNonInteractiveSceneAccessoryWithConfiguration:config];
        UISceneAccessoryRegistration *registration = [controller registerSceneAccessory:accessory];
        objc_setAssociatedObject(controller, &registrationKey, registration, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
#endif
}
