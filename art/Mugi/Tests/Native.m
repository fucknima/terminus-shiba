#import "../../../demo/app/MugiVector/MugiVector.h"
#include <assert.h>
#include <stdio.h>

static int inspect(CALayer *root, int *animated) {
    int count=0;
    assert(!root.contents);
    if ([root isKindOfClass:CAShapeLayer.class]) {
        CAShapeLayer *s=(CAShapeLayer *)root;
        assert(s.path && !CGPathIsEmpty(s.path));
        count++;
    }
    for (NSString *key in root.animationKeys) {
        CAAnimation *a=[root animationForKey:key];
        assert([a isKindOfClass:CAKeyframeAnimation.class] && a.duration>0);
        CAKeyframeAnimation *keys=(CAKeyframeAnimation *)a;
        assert(keys.keyTimes.count==keys.values.count);
        assert([keys.keyTimes.firstObject doubleValue]==0 && [keys.keyTimes.lastObject doubleValue]==1);
        (*animated)++;
    }
    for (CALayer *child in root.sublayers) count+=inspect(child,animated);
    return count;
}

static void drawAndCheck(CALayer *host, MGVClip clip) {
    const size_t n=256;
    CGColorSpaceRef cs=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(NULL,n,n,8,n*4,cs,
        (CGBitmapInfo)(kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big));
    CGColorSpaceRelease(cs);
    assert(ctx);
    CGContextScaleCTM(ctx,n/host.bounds.size.width,n/host.bounds.size.height);
    [host renderInContext:ctx];
    const unsigned char *pixels=(const unsigned char *)CGBitmapContextGetData(ctx);
    assert(pixels);
    unsigned count=0,colored=0;
    for(size_t i=0;i<n*n;i++){
        const unsigned char *p=pixels+i*4;
        if(p[3]>80)count++;
        if(p[3]>200 && (p[0]>p[1]+32 || p[1]>p[0]+32))colored++;
    }
    fprintf(stderr,"%s coverage=%u color=%u\n",MGVClips[clip].name,count,colored);
    assert(count>1000 && count<n*n*9/10 && colored>100);
    CGContextRelease(ctx);
}

int main(void) {
    @autoreleasepool {
        CALayer *host=MGVMakeLayer(64,3,MGVLounge,NO,MGVLoop);
        assert(host && host.sublayers.count==1);
        host.position=CGPointMake(123,48);
        CALayer *marker=[CALayer layer];
        [host addSublayer:marker];
        for(int j=0;j<MGVClipCount;j++) @autoreleasepool {
            MGVClip clip=(MGVClip)j;
            assert(MGVClipNamed(MGVClips[j].name)==clip);
            assert(MGVDuration(clip)>0);
            for (int mirror=0;mirror<2;mirror++) {
                assert(MGVPlay(host,clip,mirror,MGVLoop));
                int animated=0;
                int shapes=inspect(host,&animated);
                assert(shapes>0 && animated>0);
                if (clip==MGVPortrait) {
                    CALayer *art=host.sublayers.firstObject.sublayers.firstObject;
                    assert(shapes==13 && art.sublayers.count==13);
                    for (CALayer *piece in art.sublayers) {
                        assert([piece isKindOfClass:CAShapeLayer.class] && piece.name.length);
                    }
                }
                assert(MGVPlay(host,clip,mirror,MGVOnce));
                assert(MGVPlay(host,clip,mirror,MGVStill));
                animated=0;
                assert(inspect(host,&animated)>0 && animated==0);
                assert(host.sublayers.count==2 && host.sublayers.lastObject==marker);
                assert(host.position.x==123 && host.position.y==48);
                drawAndCheck(host,clip);
            }
        }
        assert(!MGVPlay(host,MGVClipCount,NO,MGVLoop));
        assert(!MGVPresent(host,MGVStand,NO,MGVStill,NAN));
        assert(!MGVShowSlot(host,-1) && !MGVShowSlot(host,MGVSlotCount));
        for (int n=0;n<MGVSlotCount;n++) assert(MGVShowSlot(host,n));
        MGVClip prev=MGVLounge;
        for(int i=0;i<1000;i++){
            MGVClip next=MGVNextReaction(prev);
            assert(next!=prev && (unsigned)next<MGVClipCount);
            prev=next;
        }
        printf("PASS: %d native clips, both directions, %d still slots\n",MGVClipCount,MGVSlotCount);
    }
    return 0;
}
