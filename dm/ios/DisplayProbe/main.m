#import "../Sources/dm_external_display.h"

@interface ProbeController : UIViewController
@end
@implementation ProbeController
- (void)loadView {
    self.view = dm_display_probe_pad(CGRectZero);
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    dm_register_external_display(self);
}
@end

@interface ProbeScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation ProbeScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
      options:(UISceneConnectionOptions *)options {
    if (![session.role isEqualToString:UIWindowSceneSessionRoleApplication] ||
        ![scene isKindOfClass:UIWindowScene.class]) return;
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [ProbeController new];
    [self.window makeKeyAndVisible];
}
@end

@interface ProbeApp : UIResponder <UIApplicationDelegate>
@end
@implementation ProbeApp
@end

int main(int argc, char **argv) {
    @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass(ProbeApp.class)); }
}
