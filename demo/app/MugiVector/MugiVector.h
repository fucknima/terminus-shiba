// Akamugi • header-only local Core Animation artwork. Include in an Objective-C or
// Objective-C++ translation unit. Link Foundation, QuartzCore and CoreGraphics.
#ifndef MUGI_VECTOR_H
#define MUGI_VECTOR_H
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <QuartzCore/QuartzCore.h>
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "MugiVectorData.h"

typedef enum { MGVStill, MGVOnce, MGVLoop } MGVPlayback;

static inline MGVClip MGVClipNamed(const char *name) {
    if (name) {
        if (strncmp(name, "mugi_", 5) == 0) name += 5;
        for (int i = 0; i < MGVClipCount; i++)
            if (strcmp(name, MGVClips[i].name) == 0) return (MGVClip)i;
    }
    return MGVClipCount;
}

static inline CFTimeInterval MGVDuration(MGVClip clip) {
    return (unsigned)clip < MGVClipCount ? (double)MGVClips[clip].frames / MGVFPS : 0;
}

// Private drawing helpers. Geometry is already in 64 pt space. Draw at the host
// size, including strokes, so scaling up never magnifies a cached raster.
static inline void MGVSetPaint(CAShapeLayer *shape, CGColorSpaceRef rgb,
                               uint32_t value, BOOL stroke) {
    CGFloat c[] = { ((value >> 16) & 255) / 255.0, ((value >> 8) & 255) / 255.0,
                    (value & 255) / 255.0, 1.0 };
    CGColorRef color = value ? CGColorCreate(rgb, c) : NULL;
    if (stroke) shape.strokeColor = color;
    else shape.fillColor = color;
    if (color) CGColorRelease(color);
}

static inline CAShapeLayer *MGVInk(MGVBrush brush, CGFloat unit, CGFloat scale,
                                   CGColorSpaceRef rgb) {
    CGMutablePathRef path = CGPathCreateMutable();
    if (!path) return nil;
    const float *v = MGVPaths + brush.first, *end = v + brush.count;
    const CGAffineTransform tr = CGAffineTransformMakeScale(unit, unit);
    while (v < end) {
        int op = (int)*v++;
        if (op == MGVMove) { CGPathMoveToPoint(path, &tr, v[0], v[1]); v += 2; }
        else if (op == MGVLine) { CGPathAddLineToPoint(path, &tr, v[0], v[1]); v += 2; }
        else if (op == MGVCubic) {
            CGPathAddCurveToPoint(path, &tr, v[0], v[1], v[2], v[3], v[4], v[5]);
            v += 6;
        } else CGPathCloseSubpath(path);
    }
    CAShapeLayer *shape = [CAShapeLayer layer];
    CGFloat pad = brush.width * unit * .5 + 1.0 / scale;
    CGRect extent = CGRectInset(CGPathGetPathBoundingBox(path), -pad, -pad);
    shape.bounds = extent;
    shape.anchorPoint = CGPointZero;
    shape.position = extent.origin;
    shape.contentsScale = scale;
    shape.lineCap = kCALineCapRound;
    shape.lineJoin = kCALineJoinRound;
    shape.lineWidth = brush.width * unit;
    shape.path = path;
    CGPathRelease(path);
    MGVSetPaint(shape, rgb, brush.fill, NO);
    MGVSetPaint(shape, rgb, brush.stroke, YES);
    return shape;
}

static inline MGVKey MGVSample(MGVTrack t, double frame) {
    const MGVKey *keys = MGVKeys + t.first;
    if (t.count < 2 || frame <= keys[0].frame) return keys[0];
    int low = 0, high = t.count - 1;
    if (frame >= keys[high].frame) return keys[high];
    while (high - low > 1) {
        int mid = (high + low) / 2;
        if (keys[mid].frame <= frame) low = mid;
        else high = mid;
    }
    MGVKey a = keys[low], b = keys[high];
    float p = (float)((frame - a.frame) / (b.frame - a.frame));
    a.x += p * (b.x-a.x); a.y += p * (b.y-a.y);
    a.degrees += p * (b.degrees-a.degrees);
    a.sx += p * (b.sx-a.sx); a.sy += p * (b.sy-a.sy);
    a.opacity += p * (b.opacity-a.opacity);
    return a;
}

static inline CATransform3D MGVMatrix(MGVKey k) {
    double r = k.degrees * (3.14159265358979323846 / 180.0);
    CGFloat c = (CGFloat)cos(r), s = (CGFloat)sin(r);
    return CATransform3DMakeAffineTransform(CGAffineTransformMake(
        c*k.sx, s*k.sx, -s*k.sy, c*k.sy, 0, 0));
}

static inline void MGVAnimate(CALayer *layer, MGVTrack track, uint16_t frames,
                              CGFloat unit, MGVPlayback playback) {
    if (playback == MGVStill || !track.flags || track.count < 2) return;
    NSMutableArray *times = [NSMutableArray arrayWithCapacity:track.count];
    NSMutableArray *position = (track.flags & MGVPosition) ? [NSMutableArray arrayWithCapacity:track.count] : nil;
    NSMutableArray *transform = (track.flags & MGVTransform) ? [NSMutableArray arrayWithCapacity:track.count] : nil;
    NSMutableArray *opacity = (track.flags & MGVOpacity) ? [NSMutableArray arrayWithCapacity:track.count] : nil;
    for (unsigned i=0; i<track.count; i++) {
        MGVKey k = MGVKeys[track.first+i];
        [times addObject:@((double)k.frame / frames)];
        if (position) {
            CGPoint p = CGPointMake(k.x * unit, k.y * unit);
            [position addObject:[NSValue valueWithBytes:&p objCType:@encode(CGPoint)]];
        }
        if (transform) [transform addObject:[NSValue valueWithCATransform3D:MGVMatrix(k)]];
        if (opacity) [opacity addObject:@(k.opacity)];
    }
    NSArray *values[] = {position,transform,opacity};
    NSString *fields[] = {@"position",@"transform",@"opacity"};
    for (int j=0;j<3;j++) {
        if (!values[j]) continue;
        CAKeyframeAnimation *a = [CAKeyframeAnimation animationWithKeyPath:fields[j]];
        a.keyTimes = times;
        a.values = values[j];
        a.duration = (double)frames / MGVFPS;
        a.calculationMode = kCAAnimationLinear;
        a.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionLinear];
        if (playback == MGVLoop) a.repeatCount = FLT_MAX;
        [layer addAnimation:a forKey:fields[j]];
    }
}

// Main thread. A change replaces only our own stage. The host retains its position,
// transform, opacity, other sublayers and all externally supplied animations.
static inline BOOL MGVPresent(CALayer *host, MGVClip clip, BOOL mirror,
                              MGVPlayback playback, double phase) {
    if (!host || (unsigned)clip >= MGVClipCount || (unsigned)playback > MGVLoop ||
        !isfinite(phase) || ![NSThread isMainThread]) return NO;
    CGRect bounds = host.bounds;
    CGFloat side = MIN(bounds.size.width,bounds.size.height);
    CGFloat scale = host.contentsScale;
    if (!isfinite(side) || side <= 0 || !isfinite(scale) || scale <= 0) return NO;
    CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    if (!rgb) return NO;
    const MGVDescriptor spec = MGVClips[clip];
    const CGFloat unit = side / MGVCanvas;
    const double frame = playback == MGVStill ? fmin(1.0, fmax(0.0,phase))*spec.frames : 0;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    CALayer *stage = [CALayer layer];
    stage.name = @"art.mugi.akamugi.v1";
    stage.bounds = CGRectMake(0,0,side,side);
    stage.position = CGPointMake(CGRectGetMidX(bounds),CGRectGetMidY(bounds));
    stage.contentsScale = scale;
    if (mirror) stage.transform = CATransform3DMakeScale(-1,1,1);
    CALayer *parts[MGVMaxNodes] = {nil};
    BOOL ready = YES;
    for (int i=0;i<spec.nodeCount;i++) {
        const MGVNode n = MGVNodes[spec.firstNode+i];
        CALayer *parent = n.parent < 0 ? stage : parts[n.parent];
        if (!parent) continue;
        if (n.content >= 0) {
            CAShapeLayer *s = MGVInk(MGVBrushes[n.content],unit,scale,rgb);
            if (!s) { ready=NO; break; }
            [parent addSublayer:s];
        } else {
            const MGVTrack track = MGVTracks[spec.firstTrack-1-n.content];
            if (!track.count) continue;
            const MGVKey key = MGVSample(track,frame);
            if (playback == MGVStill && key.opacity <= 0) continue;
            // A joint with a single path can animate the shape itself. This keeps
            // the 13 named portrait pieces as 13 direct CAShapeLayer siblings.
            const MGVNode *nodes = MGVNodes + spec.firstNode;
            BOOL single = i+1 < spec.nodeCount && nodes[i+1].parent == i &&
                nodes[i+1].content >= 0 && (i+2 == spec.nodeCount || nodes[i+2].parent != i);
            CALayer *joint;
            if (single) {
                joint = MGVInk(MGVBrushes[nodes[i+1].content],unit,scale,rgb);
                if (!joint) { ready=NO; break; }
                CGRect box = joint.bounds;
                joint.anchorPoint = CGPointMake((n.ax * unit - box.origin.x) / box.size.width,
                                                (n.ay * unit - box.origin.y) / box.size.height);
            } else {
                joint = [CALayer layer];
                joint.bounds = stage.bounds;
                joint.anchorPoint = CGPointMake(n.ax / MGVCanvas,n.ay / MGVCanvas);
            }
            joint.name = [NSString stringWithUTF8String:n.name];
            joint.position = CGPointMake(key.x * unit,key.y * unit);
            joint.contentsScale = scale;
            joint.transform = MGVMatrix(key);
            joint.opacity = key.opacity;
            parts[i] = joint;
            [parent addSublayer:joint];
            MGVAnimate(joint,track,spec.frames,unit,playback);
            if (single) ++i;
        }
    }
    CGColorSpaceRelease(rgb);
    if (ready) {
        CALayer *old = nil;
        for (CALayer *child in host.sublayers) {
            if ([child.name isEqualToString:stage.name]) {old=child; break;}
        }
        if (old) [host replaceSublayer:old with:stage];
        else [host addSublayer:stage];
    }
    [CATransaction commit];
    return ready;
}

static inline BOOL MGVPlay(CALayer *host, MGVClip clip, BOOL mirror, MGVPlayback playback) {
    if ((unsigned)clip >= MGVClipCount) return NO;
    return MGVPresent(host,clip,mirror,playback,MGVClips[clip].still);
}

static inline CALayer *MGVMakeLayer(CGFloat side, CGFloat displayScale, MGVClip clip,
                                    BOOL mirror, MGVPlayback playback) {
    if (!isfinite(side) || side<=0 || !isfinite(displayScale) || displayScale<=0 ||
        ![NSThread isMainThread]) return nil;
    CALayer *layer=[CALayer layer];
    layer.bounds=CGRectMake(0,0,side,side);
    layer.contentsScale=displayScale;
    return MGVPlay(layer,clip,mirror,playback) ? layer : nil;
}

// Mirrors the slot order in tools/akamugi_cells.json, without opening an atlas.
// This returns a vector still; use MGVWalk for continuous motion.
static inline BOOL MGVShowSlot(CALayer *host, int slot) {
    if ((unsigned)slot>=MGVSlotCount) return NO;
    const MGVSlot s=MGVSlots[slot];
    return MGVPresent(host,s.clip,s.mirror,MGVStill,s.phase);
}

// Optional action picker. The caller owns the previous choice and any touch logic.
static inline MGVClip MGVNextReaction(MGVClip previous) {
    static const MGVClip list[] = { MGVListen, MGVTilt, MGVLick, MGVWave, MGVSmile,
        MGVJump, MGVPet, MGVBow, MGVBeg, MGVCuddle, MGVButterfly, MGVBelly,
        MGVRun, MGVSnack };
    const uint32_t count = (uint32_t)(sizeof(list)/sizeof(list[0]));
    uint32_t skip = count;
    for (uint32_t i=0;i<count;i++) if (list[i]==previous) {skip=i;break;}
    uint32_t index = arc4random_uniform(count - (skip<count?1u:0u));
    return list[index+(index>=skip?1u:0u)];
}
#endif
