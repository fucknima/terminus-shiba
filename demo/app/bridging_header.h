#import <Foundation/Foundation.h>

// UI steps reported to SwiftUI.  The numeric value is the step number used by
// the status line and live log (1...9); Done/Failed are terminal states.
// Keep in sync with content_view.swift and RCDuoProgressStage in
// duo_milestone.h.
typedef NS_ENUM(NSInteger, DemoPhase) {
    DemoPhaseIdle = 0,
    DemoPhaseKASLR = 1,        // 1. 解析内核滑动 (KASLR)
    DemoPhaseKRW = 2,          // 2. 初始化内核读写
    DemoPhaseFind = 3,         // 3. 查找 SpringBoard 进程
    DemoPhaseTakeOver = 4,     // 4. 接管 SpringBoard 线程
    DemoPhaseRemoteTest = 5,   // 5. 远程调用测试
    DemoPhaseWindow = 6,       // 6. 搭建二狗窗口
    DemoPhaseImage = 7,        // 7. 载入二狗图集与物理影片
    DemoPhaseAnimation = 8,    // 8. 植入点击互动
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

/// Current SpringBoard PID from SpringBoardServices (no kernel access needed).
/// Used by the UI to clear stale pet state after a respring or reboot.
int32_t DemoCurrentSpringBoardPID(void);

/// Installs a sink for the live log lines (called on arbitrary threads, in the
/// same order they are appended to Documents/Demo.log).  Pass nil to remove.
/// The UI uses this to stream every step into the on-screen console.
void DemoSetLogSink(void (^sink)(NSString *line));
