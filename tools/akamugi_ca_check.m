// tools/akamugi_ca_check.m
// v7 CA replay check: replay the two RemoteCall film tracks in a real
// Core Animation host on macOS and read back presentationLayer values.
//
//   A) contentsRect discrete track: 90 shared cell values over 1.5 s
//      (1 slot = 1/60 s), sample at t ~= 0.5 s -> slot 30.
//   B) position path track: 91 points (x = 10*i, y = 100) over 3 s
//      (1 point = 1/30 s), sample at t ~= 1.0 s -> point 30 (x = 300).
//
// Build (CI, non-blocking):
//   clang -fobjc-arc -framework Foundation -framework AppKit \
//       -framework QuartzCore tools/akamugi_ca_check.m -o akamugi_ca_check

#import <AppKit/AppKit.h>
#import <QuartzCore/QuartzCore.h>
#include <math.h>
#include <stdio.h>

static CGRect AkamugiCellRect(unsigned cell) {
    // 16 x 10 atlas, cell_px 192: normalized contentsRect.
    return CGRectMake((CGFloat)(cell % 16) / 16.0,
                      (CGFloat)(cell / 16) / 10.0,
                      1.0 / 16.0,
                      1.0 / 10.0);
}

static BOOL AkamugiRectNear(CGRect a, CGRect b, CGFloat eps) {
    return fabs((double)(a.origin.x - b.origin.x)) <= eps &&
           fabs((double)(a.origin.y - b.origin.y)) <= eps &&
           fabs((double)(a.size.width - b.size.width)) <= eps &&
           fabs((double)(a.size.height - b.size.height)) <= eps;
}

static void AkamugiWaitUntil(CFTimeInterval target, CFTimeInterval maxWait) {
    CFTimeInterval deadline = CACurrentMediaTime() + maxWait;
    while (CACurrentMediaTime() < target && CACurrentMediaTime() < deadline) {
        @autoreleasepool {
            [[NSRunLoop currentRunLoop]
                runMode:NSDefaultRunLoopMode
                beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.002]];
        }
    }
}

int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];

        // Offscreen 402 x 874 host window (iPhone 19,2 point size).
        NSWindow *window = [[NSWindow alloc]
            initWithContentRect:NSMakeRect(-4000.0, -4000.0, 402.0, 874.0)
                      styleMask:NSWindowStyleMaskBorderless
                        backing:NSBackingStoreBuffered
                          defer:NO];
        window.releasedWhenClosed = NO;
        NSView *view = window.contentView;
        view.wantsLayer = YES;
        CALayer *host = view.layer;
        if (!host) {
            fprintf(stderr, "CA CHECK fail=no-host-layer\n");
            return 1;
        }
        host.frame = CGRectMake(0.0, 0.0, 402.0, 874.0);

        CALayer *stage = [CALayer layer];
        stage.frame = CGRectMake(0.0, 0.0, 402.0, 874.0);
        stage.contentsScale = 3.0;
        [host addSublayer:stage];

        [window orderFront:nil];
        [window displayIfNeeded];
        AkamugiWaitUntil(CACurrentMediaTime() + 0.05, 1.0);

        // Track A: contentsRect, 30 slots x 0.1 s, 3 shared cell values.
        // (100 ms slots keep a 50 ms margin around the sampled midpoint; the
        // first run sampled a 16.7 ms slot 8 ms from its edge and overslept
        // into the next slot, which proved the 1/N timing but failed the check.)
        NSValue *cells[3];
        for (unsigned c = 0; c < 3; ++c) {
            CGRect cellRect = AkamugiCellRect(c);
            cells[c] = [NSValue valueWithBytes:&cellRect
                                      objCType:@encode(CGRect)];
        }
        id values[30];
        for (unsigned i = 0; i < 30; ++i) {
            values[i] = cells[i % 3];
        }
        NSArray *contentValues = [NSArray arrayWithObjects:values count:30];

        CAKeyframeAnimation *contentAnim =
            [CAKeyframeAnimation animationWithKeyPath:@"contentsRect"];
        contentAnim.values = contentValues;
        contentAnim.calculationMode = kCAAnimationDiscrete;
        contentAnim.duration = 3.0;
        contentAnim.fillMode = kCAFillModeBoth;
        contentAnim.removedOnCompletion = NO;

        // Track B: position path, 91 equally timed points over 3 s.
        CGPoint points[91];
        for (unsigned i = 0; i < 91; ++i) {
            points[i] = CGPointMake(10.0 * (CGFloat)i, 100.0);
        }
        CGMutablePathRef path = CGPathCreateMutable();
        CGPathAddLines(path, NULL, points, 91);

        CAKeyframeAnimation *positionAnim =
            [CAKeyframeAnimation animationWithKeyPath:@"position"];
        positionAnim.path = path;
        positionAnim.calculationMode = kCAAnimationLinear;
        positionAnim.duration = 3.0;
        positionAnim.fillMode = kCAFillModeBoth;
        positionAnim.removedOnCompletion = NO;
        CGPathRelease(path);

        CFTimeInterval start = CACurrentMediaTime() + 0.10;
        contentAnim.beginTime = start;
        positionAnim.beginTime = start;
        [stage addAnimation:contentAnim forKey:@"contentsRect"];
        [stage addAnimation:positionAnim forKey:@"position"];

        // Sample slot 5 (t in [0.5, 0.6)) at its midpoint 0.55 s, 50 ms margin.
        AkamugiWaitUntil(start + 0.55, 5.0);
        CALayer *pres = stage.presentationLayer ?: stage;
        CGRect gotRect = pres.contentsRect;
        CGRect wantRect = CGRectZero;
        [cells[5 % 3] getValue:&wantRect size:sizeof(wantRect)];
        BOOL rectOK = AkamugiRectNear(gotRect, wantRect, 0.001);

        // Sample point 30 at t ~= 1.0 s (path point spacing 1/30 s = 10 pt,
        // so +/-12 pt absorbs frame/wakeup jitter).
        AkamugiWaitUntil(start + 1.008, 5.0);
        pres = stage.presentationLayer ?: stage;
        CGFloat gotX = pres.position.x;
        BOOL posOK = fabs((double)(gotX - 300.0)) <= 12.0;

        printf("CA CHECK contentsRect=%s position=%s\n",
               rectOK ? "ok" : "fail", posOK ? "ok" : "fail");
        if (!rectOK || !posOK) {
            fprintf(stderr,
                    "CA CHECK detail contentsRect=(%.5f,%.5f,%.5f,%.5f) "
                    "want=(%.5f,%.5f,%.5f,%.5f) position.x=%.2f want=300+-12 "
                    "t=%.4f presentation=%s\n",
                    gotRect.origin.x, gotRect.origin.y,
                    gotRect.size.width, gotRect.size.height,
                    wantRect.origin.x, wantRect.origin.y,
                    wantRect.size.width, wantRect.size.height,
                    gotX, CACurrentMediaTime() - start,
                    stage.presentationLayer ? "yes" : "no");
            return 1;
        }
        [window orderOut:nil];
    }
    return 0;
}
