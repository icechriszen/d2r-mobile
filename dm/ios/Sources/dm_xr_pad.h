#pragma once
#import <UIKit/UIKit.h>
#import "dm_display_pointer.h"

@interface DmXRPad : UIView
@property(nonatomic, copy) void (^event)(int phase, DmDisplayPoint cursor);
@property(nonatomic, readonly) DmDisplayPoint cursor;
- (void)invalidateGesture;
- (void)input:(int)phase at:(CGPoint)point time:(double)now;
- (void)holdAt:(double)now;
@end
