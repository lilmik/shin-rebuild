// Appended to SDL_uikitappdelegate.m so the existing SDL launch code and
// event pump run once, after the single game scene connects.
@interface ShinSceneDelegate : UIResponder <UIWindowSceneDelegate>
@end

static __weak UIWindowScene *gameScene;
UIWindowScene *ShinScene(void) { return gameScene; }

@implementation ShinSceneDelegate
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session
      options:(UISceneConnectionOptions *)options
{
    gameScene = (UIWindowScene *)scene;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        SDLUIKitDelegate *delegate = (SDLUIKitDelegate *)UIApplication.sharedApplication.delegate;
        [delegate performSelector:@selector(postFinishLaunch) withObject:nil afterDelay:0.0];
    });
}
@end

// Read the active scene on the main thread. Insets may change even when
// rotating 180 degrees leaves the drawable dimensions unchanged.
void ShinControlInsets(float *left, float *right)
{
    UIEdgeInsets insets = gameScene.keyWindow.safeAreaInsets;
    *left = insets.left;
    *right = insets.right;
}
