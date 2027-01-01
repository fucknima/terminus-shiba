# 二狗 1.0 — 全版本经验汇总

这份文档把 v1 到 v7.25（以及最终 1.0 整理）踩过的坑和验证过有效的做法压缩成一份工程手册，替代之前逐版本流水账。历史 release 已清理，代码以 1.0 为准。

## 1. 内核层（Terminus / KRW / ANE）

- **目标与布局**：目标 iPhone 18 Pro（`iPhone19,2`, iOS 27.0.1 `24A446`）的 ANE 是 subtype 11；内核布局、HWX 模板与 process layout 都从当前 kernelcache 动态推导（`kpf.c` / `kernel_layout.c`），不要写死某台设备的地址表。
- **KASLR**：`kaslr_slide.c` 通过占住匿名内存制造 pageout、回收游离内核栈页并投票恢复 slide。**教训**：不要占满 App 全部可用内存（旧日志 11543 MB RAM、App 可用约 6.5 GB 时会占 6.1 GB，只剩 ~390 MB，容易被 jetsam）。现在最多持有 5 GiB，按可用内存动态留余量（本机约 1.4 GB），余量低于一半时每轮最多释放 256 MiB。
- **KASLR / layout 缓存位置**：`krw-slide-cache.plist` 与 `krw-process-layout.plist` 都放 `Documents`；iOS 会清空 `Library/Caches`。内核缓存文件本身也从 `Documents` 读取（App 下载/导入到 `Documents/kernelcache.<machine>-<build>`）。
- **ANE 卸载延迟**：`transport.m` 的 `scheduleUnloadModel` 必须调用 `KRWExtUnloadDelayNS(KRWUnloadDelayNS)` 使用 store 校准值；否则写死 1.5 s 会把每 4 次加载限速，bootstrap 从 ~7 s 变成 63–108 s。
- **模型副本**：aned 会为每次 ANE 载入在系统数据里留下模型副本。会话结束后用 `KRWExtPurgeLoadedModels()` 清掉本次会话的副本；历史遗留用 SpringBoard DAS 的 `com.apple.aned.danglingModelsGC`（`forceRunActivities:`）异步清理，默认无按钮、无 UI。
- **host_statistics64 计数门**：重定向 cache 的 data pointer 前必须先确认 copyout count 为 0（否则并发调用可能在 memmove 里解引用瞬时 NULL），并在卸下前等待改写可见；异常中断恢复时用 `repairHostStatsCountForControl` 修复残留计数 0。
- **引导失败排查**：先看 `KASLR`/`KRW carrier selected`/`pump bootstrap` 日志；失败/取消后如果 `Documents/bulk_session.open` 残留，按 Terminus 建议重启再试。

## 2. jinsb pump 与 RemoteCall

- **Plan A**：内核只在 bootstrap 用一次；随后用 jinsb 的共享内存 pump 在 SpringBoard 主队列里执行 Objective-C 调用。不要安装 hook 异常端口。
- **同轮 retain**：返回 autoreleased 对象（`NSString`、`NSValue`、`CAKeyframeAnimation` 等）的消息，必须在**同一 pump turn** 里 `objc_retain`；分两个 turn 会在 SpringBoard 主队列排空 autorelease pool 后 UAF。
- **store 校准与 swap**：移植 jinsb 的 store 校准（`KRWExtCalibrateStores`）、`swap_ports` 的 `TH_OPT_IDLE_THREAD` / `swapDepth`，bootstrap 测试超时 30 s。
- **TRO 安全**：接管前清理陈旧 exception-action ports；dummy thread 必须按 XNU `queue_head_t` 正确摘链/重挂（v7.4/7.5 的 layout 修正），摘链后验证并 fail-closed；没有 TRO 需求时不要二次接管（v5.7 held-port）。所有 PIE 写入先确认目标仍活着（stale-target guard），避免 MTE tag fault。
- **看门狗**：长 RemoteCall 循环里每 N 次调用做一次 SpringBoard 主线程 `CFRunLoopRunInMode` 短 slice，并让 App 在后台保持运行（静默 8 kHz WAV + `UIBackgroundModes=audio` + 后台任务 + Live Activity），否则 watchdog 会杀掉 SpringBoard。
- **PID 查找**：沙盒下 `sysctl` / `libproc` / SpringBoardServices 都可能被过滤；要有内核 allproc 遍历兜底，并用内核里的 `p_comm` 校验候选，缓存后每次复用都要重新验证。
- **列表快照**：从 SpringBoard 读 `windows` / `subviews` / recognizer 数组时，先一次远程调用 `copy` 出不可变快照再 `count` / `objectAtIndex:`；否则列表在两次调用间变短会在 SpringBoard 主线程抛越界异常。
- **窗口层级**：全局悬浮需要 `difftime` 的 64 位 q0 传 `setWindowLevel:`（`1000000`）；window scene 取 `app.windows.firstObject.windowScene`；动画要在同一个 transaction / 同一个 pump turn 里和 `setHidden:NO` 一起提交，隐藏状态下提交的动画会被丢弃。
- **收走重试**：hide 首次 queued TRO handoff 偶尔失败，App 自动重试一次；收走失败时 UI 提供“再试一次收走”。

## 3. SpringBoard overlay 与内存所有权（v7.25 的教训）

- 狗是住在 SpringBoard 里的一个 64 pt `UIWindow`（tag `0x53484942`），加一个容器 view + layer；三条 `CAKeyframeAnimation` 共用 90 s 时钟：
  1. `contentsRect`：2700 个槽指向 200 个共享 cell `NSValue`（离散模式，30 fps）；
  2. `position`：1351 个点组成的 `CGPath`；
  3. `transform.scale.x`：在每次转身处 ±1，气泡层加同样的反向 track 保持文字不倒。
- 图集是 16×13 = 208 格（200 用、8 空），每格 192×192 px，PNG 3072×2496；解码后一张就占 **30.7 MB**。
- **内存 highwater 教训（2027-01-01 的 memorystatus 报告）**：v7.6 起虽然复用了 window，但每次“放”都在 SpringBoard 建新图集/动画/气泡/recognizer 并 retain，旧引用从未 release；反复“放/收”后 SpringBoard 累积几百 MB，撞上 jetsam `highwater` 被杀并 respring（报告里 SpringBoard `reason: highwater`，rpages ≈ 590 MB、峰值 ≈ 693 MB）。1.0 起：
  - 所有在 SpringBoard 取的 +1（`RCDuoRemoteMessageRetained` 返回值、`RCDuoMugiRetain`、alloc 的 window/container/view/recognizer、copy 快照）统一记入 owned 列表；
  - 收起时：隐藏 → 移除 recognizer/关联 → 移除窗口全部 subview → 逐个 `release`；
  - 每次“放”开始时释放上一轮失败 setup 留下的引用；
  - 日志 `RC DUO HIDE ... released=N` 可核对回收数量。
- 7.24 及更早版本已泄漏在 SpringBoard 的引用无法从新进程定位；升级新包后重启一次即可清掉旧账。

## 4. 影片、步态与过渡

- **时间轴**：固定 90 s / 30 fps / 2700 槽，尾部与槽 0 相位对齐，整段循环无缝；地面 y 对齐（`aka_cell_shift[]`），不再漂浮。
- **起停**：慢加速/减速斜坡（`AKA_RAMP_SLOW 3.2`）与落点 settle（`AKA_SETTLE_SLOTS 12`）；转身 5+5 槽，翻转发生在站立中间。
- **步态落脚锁（v7.23）**：源动画支撑期脚相对身体后移 `2×reach`，影片步幅必须等于 `2×reach / stance`：
  - walk：reach 6 pt、stance .62 → `12.0 / 0.62` pt/周期（36.3 pt/s）；
  - trot：reach 7 pt、stance .46 → `14.0 / 0.46` pt/周期（76.1 pt/s）；
  - run：reach 8 pt、stance .30 → `16.0 / 0.30` pt/周期（133.3 pt/s）。
  这样每槽身体位移与脚相对位移大小相等方向相反，加速/巡航/减速全程贴地；非跳跃单槽位移上限 4.5 pt、跳跃 16 pt。
- **过渡**：
  - 站↔坐、站↔趴用自定义索具过渡格（`sit_down/sit_up/lie_down/lie_up`，各 4 帧，进度 .30/.55/.76/.92）；
  - 所有 23 处连续动作边界用矢量状态插值的 2 格过渡（4 槽/格）；
  - `drowsy/sleep/wake` 用 lounge 索具连续实现；
  - `snack` 因 meal 索具侧视无法从 sit 平滑衔接，权重设为 0（格子保留）。
- **验证**：`tools/akamugi_check.c` 对 527 个种子 × 3 种屏幕尺寸检查位移/边界/覆盖/步态采样；改配方面板后必跑。

## 5. 点击气泡与 UI

- 点击互动从早期贴纸改为头顶气泡：6 组短语（hello/mad/pet/bark/hungry/sleepy）× 14 帧 = 84 张 PNG（216×78）；单击/双击分别触发不同预设；多宿主（所有可见 SpringBoard 窗口）都挂 recognizer，收走时逐个移除。
- 宠物名统一叫“二狗”（App 显示名、界面、日志、气泡），App 内不再放编号步骤列表和四块功能介绍（7.17 起收敛）。
- 1.0 界面：统一 20 pt 圆角卡片；头部状态卡 + 情境化操作卡（启动 / 活跃 / 进行中 / 失败 / 收走）+ 内核缓存卡 + 实时日志（可复制）+ 版本页脚；实时日志保留终端等宽风格与自动滚动。
- 版本号与构建号从 `Info.plist` 读取，UI 不再写死旧版本。

## 6. 发布与验证流程

- CI（`.github/workflows/build-shiba-ipa.yml`）：`audit_static.py` → `akamugi_check.c`（527×3）→ 未签名构建 → bundle 校验（版本、Live Activity、84 气泡、无旧 fx PNG、无 kernelcache）→ 打包 IPA → 自动发布。
- `tools/akamugi_render.py --check` 校验图集与报告一致；`tools/akamugi_gait_check.mjs` 校验步态。
- 分支/仓库整理后只保留二狗 1.0 正式发布与 `kernelcaches` 清单 release；旧版本全部清理。
- 1.0 变更：Bundle ID 改为 `com.er.gou`（小组件 `com.er.gou.widgets`），后台下载 session 为 `com.er.gou.kernelcache`，默认存储键统一为 `ergou.*`；删除未使用的研究脚本、旧上游工程/设备表/preflight 与历史流水文档。
