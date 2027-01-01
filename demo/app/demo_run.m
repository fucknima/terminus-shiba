#import "bridging_header.h"
#import "bulk_session_lease.h"
#import "demo_target.h"
#import "remotecall/duo_milestone.h"
#import "remotecall/duo_worker_io.h"
#import "krw.h"
#import "krw_private.h"
#import "transport.h"
#import "rc_compat.h"
#import "remotecall.h"
#import <UIKit/UIKit.h>
#import <CoreFoundation/CoreFoundation.h>
#import <dlfcn.h>
#import <unistd.h>

static int32_t DemoSpringBoardPIDFallback(void)
{
    pid_t known = RCDuoLastKnownSpringBoardPID();
    return known > 1 ? (int32_t)known : -1;
}

int32_t DemoCurrentSpringBoardPID(void)
{
    static void *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        handle = dlopen(
            "/System/Library/PrivateFrameworks/SpringBoardServices.framework/SpringBoardServices",
            RTLD_NOW);
    });
    if (!handle) return DemoSpringBoardPIDFallback();
    typedef BOOL (*LookupFn)(CFStringRef, pid_t *);
    LookupFn lookup =
        (LookupFn)dlsym(handle, "SBSProcessIDForDisplayIdentifier");
    if (!lookup) return DemoSpringBoardPIDFallback();
    pid_t pid = 0;
    BOOL ok = lookup(CFSTR("com.apple.springboard"), &pid);
    if ((!ok || pid <= 1) &&
        !lookup(CFSTR("com.apple.SpringBoard"), &pid)) {
        return DemoSpringBoardPIDFallback();
    }
    return pid > 1 ? (int32_t)pid : DemoSpringBoardPIDFallback();
}

static NSLock *gDemoLogSinkLock;
static void (^gDemoLogSink)(NSString *);
static dispatch_once_t gDemoLogSinkOnce;

void DemoSetLogSink(void (^sink)(NSString *))
{
    dispatch_once(&gDemoLogSinkOnce, ^{
        gDemoLogSinkLock = [NSLock new];
    });
    [gDemoLogSinkLock lock];
    gDemoLogSink = [sink copy];
    [gDemoLogSinkLock unlock];
}

static void DemoLog(NSString *line)
{
    NSLog(@"[Demo] %@", line);
    static NSFileHandle *handle;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        NSString *path = [NSHomeDirectory()
            stringByAppendingPathComponent:@"Documents/Demo.log"];
        [NSFileManager.defaultManager createFileAtPath:path
                                              contents:nil
                                            attributes:nil];
        handle = [NSFileHandle fileHandleForWritingAtPath:path];
        [handle seekToEndOfFile];
    });

    NSData *data = [[line stringByAppendingString:@"\n"]
        dataUsingEncoding:NSUTF8StringEncoding];
    @try {
        [handle writeData:data];
        fsync(handle.fileDescriptor);
    } @catch (__unused NSException *exception) {
    }
    /* Stream the same line to the in-app console (v7.6).  The block is
     * called outside the lock so a slow consumer can never deadlock a
     * logging thread. */
    dispatch_once(&gDemoLogSinkOnce, ^{
        gDemoLogSinkLock = [NSLock new];
    });
    void (^sink)(NSString *) = nil;
    [gDemoLogSinkLock lock];
    sink = gDemoLogSink;
    [gDemoLogSinkLock unlock];
    if (sink) sink(line);
}

static void ReportRemoteCallStage(void (^report)(DemoPhase), NSInteger stage)
{
    switch (stage) {
        case 0: report(DemoPhaseFind); break;
        case 1: report(DemoPhaseTakeOver); break;
        case 2: report(DemoPhaseRemoteTest); break;
        case 3: report(DemoPhaseWindow); break;
        case 4: report(DemoPhaseImage); break;
        case 5: report(DemoPhaseAnimation); break;
        case 6: report(DemoPhaseRestore); break;
        default: break;
    }
}

/* aned keeps a patched copy of every ANE model the KRW transport loaded
 * (System Data grows hundreds of MB per session).  Purge them after the
 * kernel session is closed, off the main path. */
static void DemoPurgeLoadedModels(void)
{
    static dispatch_queue_t queue;
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        queue = dispatch_queue_create("demo.krw.purge",
            dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,
                                                    QOS_CLASS_UTILITY, 0));
    });
    dispatch_async(queue, ^{
        double started = CFAbsoluteTimeGetCurrent();
        NSUInteger removed = KRWExtPurgeLoadedModels();
        if (removed > 0) {
            DemoLog([NSString stringWithFormat:
                @"[KRW] %lu model copies removed in %.1f s",
                (unsigned long)removed,
                CFAbsoluteTimeGetCurrent() - started]);
        }
    });
}

/* Terminus 3.x keeps a persistent socket carrier until krw_deinit().  Release
 * it whenever no RemoteCall session is running so killing the app can never
 * leave a kernel receive queue pointing at an app-backed page. */
static void ReleaseKRW(void)
{
    if (!krw_is_ready()) return;
    int status = krw_deinit();
    DemoLog([NSString stringWithFormat:@"[KRW] krw_deinit=%d error=%@",
        status, krw_last_error().length ? krw_last_error() : @"none"]);
    DemoPurgeLoadedModels();
}

static BOOL RunDuo(void (^report)(DemoPhase))
{
    CGSize screenSize = UIScreen.mainScreen.bounds.size;
    krw_duo_set_overlay_screen_size(screenSize.width, screenSize.height);
    RCDuoWorkerIOPrepareLocalToken();
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        RCDuoWorkerIOServer();
    });

    RCDuoWorkerIO io = {.fd = -1};
    NSError *error = nil;
    BOOL connected = RCDuoWorkerIOConnect(&io, NULL, &error);
    BOOL attached = connected && krw_duo_attach_worker_io(&io, &error);
    BOOL passed = attached && krw_duo_remote_call(^(NSInteger stage) {
        ReportRemoteCallStage(report, stage);
    }, ^(NSString *line) {
        DemoLog(line);
    }, &error);

    if (attached) krw_duo_detach_worker_io();
    if (io.fd >= 0 && !krw_duo_worker_io_quarantined()) {
        RCDuoWorkerIOQuiesce(&io, NULL);
        RCDuoWorkerIOClose(&io);
    }
    if (!passed) {
        DemoLog([NSString stringWithFormat:@"Duo RemoteCall failed: %@",
            error.localizedDescription ?: @"unknown error"]);
    }
    return passed;
}

static void DemoAdoptCachedSpringBoardPID(void)
{
    NSInteger cached = [[NSUserDefaults standardUserDefaults]
        integerForKey:@"ergou.pet.sbpid"];
    if (cached > 1 && cached <= INT32_MAX) {
        RCDuoSetCachedSpringBoardPID((pid_t)cached);
    }
}

static BOOL RunDuoStopOnce(void (^progress)(NSInteger step))
{
    DemoLog(@"[Stop] begin");
    RCDuoWorkerIOPrepareLocalToken();
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        RCDuoWorkerIOServer();
    });

    RCDuoWorkerIO io = {.fd = -1};
    NSError *error = nil;
    BOOL connected = RCDuoWorkerIOConnect(&io, NULL, &error);
    DemoLog([NSString stringWithFormat:@"[Stop] connect=%d error=%@",
        connected, error.localizedDescription ?: @"none"]);
    BOOL attached = connected && krw_duo_attach_worker_io(&io, &error);
    DemoLog([NSString stringWithFormat:@"[Stop] attached=%d error=%@",
        attached, error.localizedDescription ?: @"none"]);
    BOOL passed = attached && krw_duo_remote_hide_overlay(
        ^(NSInteger stage) {
            NSInteger step = 0;
            switch (stage) {
                case 0: step = 1; break;  // find SpringBoard
                case 1: step = 2; break;  // take over SpringBoard thread
                case 2: step = 3; break;  // remote getpid check
                case 3: step = 4; break;  // hide the pet window + gestures
                case 6: step = 5; break;  // restore state and finish
                default: break;
            }
            if (step > 0 && progress) progress(step);
        },
        ^(NSString *line) {
            DemoLog(line);
        }, &error);
    DemoLog([NSString stringWithFormat:@"[Stop] hide_overlay=%d error=%@",
        passed, error.localizedDescription ?: @"none"]);

    if (attached) krw_duo_detach_worker_io();
    if (io.fd >= 0 && !krw_duo_worker_io_quarantined()) {
        RCDuoWorkerIOQuiesce(&io, NULL);
        RCDuoWorkerIOClose(&io);
    }
    if (!passed) {
        DemoLog([NSString stringWithFormat:@"Duo Hide failed: %@",
            error.localizedDescription ?: @"unknown error"]);
    }
    return passed;
}

static BOOL RunDuoStop(void (^progress)(NSInteger step))
{
    BOOL passed = RunDuoStopOnce(progress);
    if (!passed) {
        /* The queued TRO handoff sometimes fails to wake the helper on the
         * first try (device log: "queued TRO helper failed to return"), and
         * the next session clears the stale action ports and gets through.
         * Give the hide one automatic retry so a single tap still puts the
         * pet away. */
        DemoLog(@"[Stop] retrying once after a failed hide session");
        passed = RunDuoStopOnce(progress);
    }
    return passed;
}

void RemoteCallStop(void (^progress)(NSInteger step), void (^done)(BOOL))
{
    void (^stepBlock)(NSInteger) = [progress copy];
    void (^report)(BOOL) = [done copy];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        RCDemoTarget target = RCDemoCurrentTarget(NULL, NULL);
        BOOL x1RemoteCall = target == RCDemoTargetDuo24A94425 ||
            target == RCDemoTargetX1Phone24A446;
        if (!x1RemoteCall) {
            DemoLog(@"RemoteCallStop: unsupported target for overlay cleanup");
            report(NO);
            return;
        }
        DemoLog(@"[Stop] requested by app");
        if (!krw_is_ready()) {
            int status = krw_init(^(NSString *line) { DemoLog(line); });
            if (status != KRWStatusOK) {
                DemoLog([NSString stringWithFormat:
                    @"[Stop] krw_init failed: %@", krw_last_error()]);
                DemoPurgeLoadedModels();
                report(NO);
                return;
            }
        }
        if (stepBlock) stepBlock(1);
        DemoAdoptCachedSpringBoardPID();
        BOOL passed = RunDuoStop(stepBlock);
        ReleaseKRW();
        report(passed);
    });
}

static BOOL RunLegacy(KRWInfo info, void (^report)(DemoPhase))
{
    rc_compat_init(info.kernelSlide);

    NSString *error = nil;
    if (!RCBulkSessionBegin(&error)) {
        DemoLog([NSString stringWithFormat:
            @"bulk session begin failed; reboot before retrying: %@", error]);
        return NO;
    }

    int status = rc_run(^(NSInteger stage) {
        ReportRemoteCallStage(report, stage);
    });

    NSString *endError = nil;
    if (!RCBulkSessionEnd(&endError)) {
        DemoLog([NSString stringWithFormat:
            @"bulk session end failed; reboot before retrying: %@", endError]);
        return NO;
    }
    if (status != 0) {
        DemoLog([NSString stringWithFormat:@"RemoteCall failed: %d", status]);
        return NO;
    }
    return YES;
}

void RemoteCallRun(void (^phase)(DemoPhase))
{
    void (^report)(DemoPhase) = [phase copy];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSString *machine = nil;
        NSString *build = nil;
        RCDemoTarget target = RCDemoCurrentTarget(&machine, &build);
        if (target == RCDemoTargetUnsupported) {
            DemoLog([NSString stringWithFormat:@"unsupported target %@/%@",
                machine, build]);
            report(DemoPhaseFailed);
            return;
        }

        if (target == RCDemoTargetLegacy24B156) {
            NSString *error = nil;
            if (!RCBulkSessionAdmit(&error)) {
                DemoLog(error);
                report(DemoPhaseFailed);
                return;
            }
        }

        report(DemoPhaseKASLR);
        int status = krw_init(^(NSString *line) {
            DemoLog(line);
            NSString *lower = line.lowercaseString;
            if ([lower containsString:@"kaslr resolved"] ||
                [lower containsString:@"kaslr and derived target"] ||
                [line containsString:@"KASLR RESOLVED"] ||
                [line containsString:@"KASLR CACHE HIT"] ||
                [line containsString:@"KASLR PASS"]) {
                report(DemoPhaseKRW);
            }
        });
        if (status != KRWStatusOK) {
            DemoLog([NSString stringWithFormat:@"krw_init failed: %@",
                krw_last_error()]);
            DemoPurgeLoadedModels();
            report(DemoPhaseFailed);
            return;
        }

        KRWInfo info = krw_info();
        DemoLog([NSString stringWithFormat:@"krw ready slide=%#llx base=%#llx",
            info.kernelSlide, info.kernelBase]);

        report(DemoPhaseFind);
        BOOL x1RemoteCall = target == RCDemoTargetDuo24A94425 ||
            target == RCDemoTargetX1Phone24A446;
        if (x1RemoteCall) DemoAdoptCachedSpringBoardPID();
        BOOL passed = x1RemoteCall ? RunDuo(report) :
            RunLegacy(info, report);
        if (passed && x1RemoteCall) {
            pid_t known = RCDuoLastKnownSpringBoardPID();
            if (known > 1) {
                [[NSUserDefaults standardUserDefaults]
                    setInteger:(NSInteger)known forKey:@"ergou.pet.sbpid"];
            }
        }
        /* The pet's animations and gesture recognisers live inside
         * SpringBoard; KRW is no longer needed once the session restored. */
        ReleaseKRW();
        report(passed ? DemoPhaseDone : DemoPhaseFailed);
    });
}
