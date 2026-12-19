#if DM_XREAL_GAME
#include "../../host/dm_display.h"
#import "dm_xr_pad.h"

@implementation DmXRPad {
    DmDisplayPointer _pointer;
    UILabel *_pad, *_action, *_back;
    __weak UITouch *_finger;
    NSInteger _zone;
    BOOL _pressed;
    double _start;
}
- (UILabel *)tile:(NSString *)title {
    UILabel *v = [UILabel new];
    v.text = title;
    v.numberOfLines = 2;
    v.textAlignment = NSTextAlignmentCenter;
    v.font = [UIFont systemFontOfSize:19 weight:UIFontWeightMedium];
    v.adjustsFontSizeToFitWidth = YES;
    v.textColor = [UIColor colorWithRed:0.91 green:0.8 blue:0.6 alpha:1];
    v.backgroundColor = [UIColor colorWithWhite:0.08 alpha:1];
    v.layer.cornerRadius = 18;
    v.clipsToBounds = YES;
    v.layer.borderWidth = 1;
    v.layer.borderColor = [v.textColor colorWithAlphaComponent:0.45].CGColor;
    [self addSubview:v];
    return v;
}
- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.backgroundColor = UIColor.blackColor;
        self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        _pointer.cursor = (DmDisplayPoint){.5,.5};
        BOOL zh = [NSLocale.preferredLanguages.firstObject hasPrefix:@"zh"];
        _pad = [self tile:zh ? @"滑动移动光标  ·  轻点确认\n长按拖放" : @"Swipe to move  ·  Tap to select\nHold to drag"];
        _action = [self tile:zh ? @"操作" : @"Action"];
        _back = [self tile:zh ? @"返回" : @"Back"];
    }
    return self;
}
- (DmDisplayPoint)cursor { return _pointer.cursor; }
- (void)layoutSubviews {
    [super layoutSubviews];
    CGRect r = CGRectInset(UIEdgeInsetsInsetRect(self.bounds, self.safeAreaInsets),16,16);
    CGFloat w = floor(r.size.width * .73), h = floor((r.size.height - 12) * .5);
    _pad.frame = CGRectMake(r.origin.x,r.origin.y,w,r.size.height);
    _action.frame = CGRectMake(r.origin.x+w+12,r.origin.y,r.size.width-w-12,h);
    _back.frame = CGRectOffset(_action.frame,0,h+12);
}
- (void)invalidateGesture {
    if (_pressed && self.event) self.event(3,_pointer.cursor);
    dm_pointer_end(&_pointer,true);
    _zone = 0; _finger = nil; _pressed = NO;
    _action.alpha = _back.alpha = _pad.alpha = 1;
}
- (void)holdAt:(double)now {
    if (_zone == 1 && !_pressed && !_pointer.moved && now - _start >= .38) {
        _pressed = YES;
        _pad.alpha = .6;
        self.event(0,_pointer.cursor);
    }
}
- (void)input:(int)phase at:(CGPoint)p time:(double)now {
    if (!self.event || self.hidden || phase == 3) { [self invalidateGesture]; return; }
    if (phase == 0) {
        _start = now;
        if (CGRectContainsPoint(_pad.frame,p)) {
            _zone = 1;
            dm_pointer_begin(&_pointer,(DmDisplayPoint){p.x,p.y});
        } else if (CGRectContainsPoint(_action.frame,p)) {
            _zone = 2; _pressed = YES; _action.alpha = .6; self.event(0,_pointer.cursor);
        } else if (CGRectContainsPoint(_back.frame,p)) {
            _zone = 3; _back.alpha = .6;
        }
        return;
    }
    if (!_zone) return;
    if (_zone == 1) {
        CGFloat scale=100.0/dm_display_read().speed;
        dm_pointer_move(&_pointer,(DmDisplayPoint){p.x,p.y},_pad.bounds.size.width*scale,_pad.bounds.size.height*scale);
        if (_pointer.moved) self.event(_pressed ? 1 : 4,_pointer.cursor);
        if (phase == 2) {
            BOOL tap = dm_pointer_end(&_pointer,false);
            if (tap && !_pressed) self.event(0,_pointer.cursor);
            if (tap || _pressed) self.event(2,_pointer.cursor);
        }
    } else {
        if (!CGRectContainsPoint(_zone == 2 ? _action.frame : _back.frame,p)) {
            [self invalidateGesture]; return;
        }
        if (phase == 2) self.event(_zone == 2 ? 2 : 5,_pointer.cursor);
    }
    if (phase == 2) { _pressed = NO; [self invalidateGesture]; }
}
- (void)touchesBegan:(NSSet<UITouch *> *)ts withEvent:(UIEvent *)e {
    if (_finger) return;
    _finger = ts.anyObject;
    [self input:0 at:[_finger locationInView:self] time:CACurrentMediaTime()];
}
- (void)touchesMoved:(NSSet<UITouch *> *)ts withEvent:(UIEvent *)e {
    if (_finger && [ts containsObject:_finger])
        [self input:1 at:[_finger locationInView:self] time:CACurrentMediaTime()];
}
- (void)touchesEnded:(NSSet<UITouch *> *)ts withEvent:(UIEvent *)e {
    if (_finger && [ts containsObject:_finger]) {
        [self input:2 at:[_finger locationInView:self] time:CACurrentMediaTime()];
        _finger = nil;
    }
}
- (void)touchesCancelled:(NSSet<UITouch *> *)ts withEvent:(UIEvent *)e { [self invalidateGesture]; }
@end
#endif
