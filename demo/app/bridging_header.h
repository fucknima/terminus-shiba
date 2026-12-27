#import <Foundation/Foundation.h>

// UI steps reported to SwiftUI.  The numeric value is the step number shown in
// the live list (1...9); Done/Failed are terminal states.  Keep in sync with
// content_view.swift and RCDuoProgressStage in duo_milestone.h.
typedef NS_ENUM(NSInteger, DemoPhase) {
    DemoPhaseIdle = 0,
    DemoPhaseKASLR = 1,        // 1. 解析内核滑动 (KASLR)
    DemoPhaseKRW = 2,          // 2. 初始化内核读写
    DemoPhaseFind = 3,         // 3. 查找 SpringBoard 进程
    DemoPhaseTakeOver = 4,     // 4. 接管 SpringBoard 线程
    DemoPhaseRemoteTest = 5,   // 5. 远程调用测试
    DemoPhaseWindow = 6,       // 6. 搭建柴犬窗口
    DemoPhaseImage = 7,        // 7. 放置柴犬图片
    DemoPhaseAnimation = 8,    // 8. 启动弹跳动画
    DemoPhaseRestore = 9,      // 9. 恢复现场并完成
    DemoPhaseDone = 10,
    DemoPhaseFailed = 11,
};

/// Runs KASLR + the kernel exploit (via the KRW engine) and then the RemoteCall
/// overlay demo.  Executes on a background queue; the block is called on that
/// queue and must hop to the main queue itself.
void RemoteCallRun(void (^phase)(DemoPhase phase));

/// Hides the overlay installed by RemoteCallRun (fresh RemoteCall session).
/// The progress block reports stop step numbers 1...5 on the background
/// queue; the done block is called on the background queue with the result.
void RemoteCallStop(void (^progress)(NSInteger step), void (^done)(BOOL ok));

/// Best-effort synchronous stop used from applicationWillTerminate so a
/// walking pet does not leave SpringBoard parked while the app exits.
void RemoteCallPetTerminateCleanup(void);
