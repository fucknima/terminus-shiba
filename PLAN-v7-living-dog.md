# v7 计划：用 PR #1 最新赤麦素材做一只会自己走路的活狗

目标（岚的定义）：活生生的狗；用最新 PR 里的素材、按里面的形象；他自己在屏幕里走动；符合基本物理规则。

## 1. 现状判定（为什么 v6.1 不是活狗）

- v6.1 装进 SpringBoard 的是 `MGVPortrait` 轻量片段：13 个 CAShapeLayer，只有趴卧、耳朵、尾巴、眨眼、呼吸。
  狗不迈腿；位移是 60 s 预烘的 3×4 区巡游（0.12 s 一槽 = 8.3 fps），身体是 9×3 档挤压/倾斜查表；
  没有速度、加速度、重力、碰撞任何概念，走哪都是趴着平移。
- v6.1 没有真机日志（v6.0 死在 `step=art`，v6.1 只修了 skip 条件，work/v61_notes 写的是“应看到”的日志）。
- 调用预算已经顶到：v6.1 的 portrait 13 层 + 18 动画 + 411 个关键帧 NSValue（粗估静帧就 ~1300 次调用），
  再加 v6.0 的 FX 逐帧 PNG 字节推送（每帧最多 0x1F00 B，80 B/次 spill；18 帧 1–3 KB/帧 ≈ 200–700 次，贴上限 ≈ 1800 次），
  总量粗估 2000+ 次，贴着 v5.3 崩溃时的 2259 次中断点。这条路不能继续往上叠层。
- 本地素材是旧快照：`demo/app/MugiVector/MugiVector.h|Data.h` 是 PR 较早一版（473,903 B，29 个动作，没有 `MGVRun`，
  MGVMaxNodes=151，lounge 360 帧、walk 151 节点）。PR 头部（3f5bed97，v6.1 打包之后又改过）已重画并改数据：
  `MGVRun` 22 帧、`MGVComicPanels` / `MGVComicFrames=1183` 新增，MGVMaxNodes=128，walk 128 节点/93 笔刷，
  lounge 300、sit 210、drowsy 195、sleep 240、snack 150。**“按最新 PR 的形象”第一步必须换头。**

## 2. 验收标准

1. 形象：六格与 walk/trot/run 抽帧和 PR `Preview.svg` 并排对照一致（同源渲染）；仓库无手画/旧精灵图。
2. 步态与物理（可测）：
   - walk 27 帧/0.9 s 步幅 8.5 pt（9.44 pt/s），trot 18 帧/0.6 s 步幅 10 pt（16.67 pt/s），run 22 帧/0.733 s 步幅初值 24 pt（32.7 pt/s）；
     任何槽地面速度 = 步幅 × 当前步频，**脚底相对地面的位移 ≤ 0.5 pt**。
   - 加/减速 ≤ 60 pt/s²，靠步周期拉长/缩短（步幅恒定）实现，不瞬移、不滑行、不倒着走。
   - 掉头：先减速到 0 → 停 0.20–0.30 s → 镜像翻转 → 反向加速。
   - 跳跃：jump 片段滞空窗口内叠加抛物线（g 初值 600–900 pt/s²，跳高 40–60 pt），落地回到基准 y，落点 x 偏移 = vx·T_air。
   - 边界：按每格墨迹包围盒算活动范围，不裁耳/尾/影；碰边 = clamp + 速度清零 + 掉头。
   - 2D 平面行走，|vy| ≤ 0.5|vx|（不竖着飘）。
3. 生活感：60 s 循环里至少 走/小跑/奔跑、1 次跳、1 次嗅、1 次坐、1 次挠、1 次打盹或睡、1 次吃；相邻同动作不连播；
   循环接缝槽 1799→0 位置/速度/帧/朝向/镜像完全一致。
4. 互动：单指爱心、双指星光、三指音符保留（PR effects 帧，64 px）。
5. 稳定：放出 PASS、setup_ms ≤ 12 s、桩计数 ≤ 900 次 RemoteCall；真机 3 次放出+收走不崩；收走隐藏 + 摘手势。

## 3. 三条硬约束（决定架构）

1. **一次安装**：装完 SpringBoard 里没有我们的进程和定时器，之后没有远程调用。所以“自己走”只能把 60 s 的时间轴在安装那一刻烘进 Core Animation；
   “自主”= 每次安装用时钟种子生成不同路线（不是运行时 AI）。点击反应用内置 UIImageView 动画（startAnimating），狗本体时间轴不可被点击改写。
2. **RemoteCall 预算**：每次远程调用 = 一次 Mach 异常往返（含两次 ANE model load）；`RCDuoRemoteWriteBytes` 按 80 B/次 spill。
   已证数据：v5.3 在 ~2259 次中断；v5.6/v5.7 影片线 ~900 次、11.3 s PASS；v5.8 12.0 s PASS。安全区 ≤ ~1200 次 / ≤ 12 s。
3. **矢量逐层重放不可行**：PR 头部 walk = 128 节点 / 93 笔刷 / 48 种 (fill,stroke,width) / 1027 点 / 19 条 transform 轨 + 9 条 position 轨 / 473 key。
   按 v6.1 的逐节点做法，光一个 walk 姿态就 2000+ 次调用（还没算 sit/sniff/sleep 的切换和动画 key 的 NSValue）。
   结论：**画面必须栅格化进图集，结构回到 v5.6/v5.7 实机验证过的 “单层影片”**。

## 4. 方案：PR 矢量 → 图集 → 物理影片（单时钟）

```
PR 头部 MugiVectorData.h（source of truth）
   → ① 取帧清单（160 格）
   → ② 构建期工具用 PR 自己的节点/笔刷/关键帧在 CGBitmapContext 上渲染出 16×10 图集（每格 192×192 px = 64 pt @3×）
   → ③ 宿主机固定步长物理模拟 + 行为调度（1/30 s，60 s = 1800 槽）→ 槽表：cell、x、y、镜像、跳
   → ④ RemoteCall 装：图集 + contentsRect 翻页轨 + position 路径轨 + 镜像轨 + FX/手势
   → ⑤ 屏上 30 fps 翻页 + 路径 + 镜像 = 会走会跳会坐会睡的赤麦
```

### 4.1 图集（16×10 = 160 格，每格 192 px，透明底）

| 片段 | 取帧 | 格数 | 播放 |
| --- | --- | ---: | --- |
| walk | 27 帧全取 | 27 | 30 fps |
| trot | 18 帧全取 | 18 | 30 fps |
| run（dash） | 22 帧全取 | 22 | 30 fps |
| jump | 按节拍取 | 12 | 15 fps（每格 2 槽） |
| sit | 含抬头节拍 | 8 | 10 fps |
| stand | 呼吸/眨眼 | 4 | 7.5 fps |
| sniff | 均匀 | 8 | 10 fps |
| scratch | 均匀 | 4 | 10 fps |
| lounge | 均匀 | 8 | 8 fps |
| drowsy | 均匀 | 4 | 6 fps |
| sleep | 均匀 | 4 | 5 fps |
| snack（含碗） | 均匀 | 6 | 8 fps |
| bow / yawn | 各 4 | 8 | 10 fps |
| 备用 | — | 29 | — |

- 生成工具：`tools/gen_akamugi_atlas.m`（macOS/CI）：include PR 头部 `MugiVectorData.h`，`MGVPresent(pet, clip, NO, MGVStill, frame/frames)` 定位到指定帧，`renderInContext` 到 192 px 格
  （PR 自带 `Tests/Native.m` 已在 macOS 上这么画过），输出 `demo/app/akamugi_film.png` + 18 张 64 px 的 `akamugi_fx_*.png`。
- 为什么绕过 RemoteCall 推字节：80 B/次；1.5–4 MB 图集 = 数万次调用。Bundle 路径字符串 + SpringBoard `imageWithContentsOfFile:` 是 v5.2–v5.7 实机走通的（1 次调用）。
  （备选：App 启动时把图集渲染到自己的 tmp 文件、传路径；v7 先用 bundle。）
- 体积：图集 3072×1920，解码 RGBA 23.6 MB，PNG 预计 2–5 MB；SpringBoard 主线程解码 ~0.1–0.2 s（可接受；偏大就降到 16×8=128 格）。
- 画布 64 pt 1:1（`RCDuoMugiPetSize = 64`）；改 80/96 pt 只需换格尺寸（240/288 px），调用数不变。

### 4.2 物理 + 行为（宿主机预计算，dt = 1/30 s，60 s = 1800 槽）

状态：`pos(x,y)`、`vx, vy`、`heading(±1)`、`gait(walk|trot|run|none)`、`phase∈[0,1)`、`activity`、`timer`、hop 的 `z(t)`。

- **步态锁定**：`phase += dt / T_cycle(t)`；`speed = stride / T_cycle(t)`；槽的 cell = 该步态第 round(phase×frames) 帧；`T_cycle` 限幅 [0.75×, 1.35×] 标称。
  加/减速 = 拉长/缩短步周期，步幅恒定 → 脚永远贴地。
  标称：walk 0.9 s / 8.5 pt；trot 0.6 s / 10 pt；run 0.733 s / 24 pt（dash 无片段内位移，步幅由宿主定，预览里调）。
  速度窗（T_cycle 在标称 0.75×–1.35×，run 放到 1.45×）：walk 7.0–12.6 | trot 12.3–22.2 | run 22.6–43.6 pt/s；
  升档/降档在窗口交叠处换步态，`a_x` 输出 ≤ 60 pt/s²。
- **停下**：减到 cycle 拉满仍 < 7 pt/s 时，在步周期边界切 stand 格；不截半步。
- **掉头**：max 减速到 0 → 停 0.20–0.30 s（stand 格）→ heading 取反（镜像轨在该时刻翻转）→ 反向加速。
- **纵向**：`vy` 限 ≤ 0.5|vx| 趋向目标 y（巡游是 2D 平面，侧视精灵，横向为主）。
- **跳**：随机/定点插 jump 段（12 格 @15 fps ≈ 0.8 s）；滞空窗口从槽表量出（PR 的 u∈[0.223,0.776]），容器在窗口内叠加
  `y(t) = y0 − (v0 t − ½ g t²)`，g=600–900，v0 = g·T_air/2 → 跳高 40–60 pt；同时 `x += vx·t`（vx ≤ 120）；窗口外不动。落地后回到基准 y。
- **边界/碰撞**：先统计所有 cell 的墨迹并集包围盒 [x0..x1]×[y0..y1]（64 pt 画布内），允许中心范围
  `cx ∈ [32−x0, W−x1+32]`、`cy ∈ [32−y0, H−y1+32]`。越界 = clamp + 清零速度 + 掉头/换目标。整屏可走，不设安全带（沿用 v6.0 决定）。
- **行为调度**（时钟种子，装一次变一次；六格剧情段固定）：
  - 60 s 分镜：
    1. 0–3 s 趴卧听动静（lounge 格 @8 fps）
    2. 3–5.9 s 起身 → run 4 个步幅横穿约 160–190 pt（run 22 帧 × 4）
    3. 5.9–8.4 s 坐下仰头等饭（sit）
    4. 8.4–10.9 s 吃饭（snack，自带碗）
    5. 10.9–12.9 s 侧躺打盹（drowsy）
    6. 12.9–16.9 s 蜷睡（sleep）→ 醒（yawn/stand）
    7. 16.9–56 s 自由巡游（~39 s）：3–5 段行程；3×4 区域洗牌袋选目标点（避开最近 2 个）；
       按距离选步态：<90 pt 走、90–220 pt 小跑、>220 pt 小跑+一段奔跑；
       到点按权重抽休息动作（sit/sniff/scratch/lounge/snack/drowsy/sleep/bow/yawn/stand）播 2–5 s（睡 5–8 s）；
       全程插入 1–2 次跳。
    8. 56–59.2 s 走回 home 点，减速停稳
    9. 59.2–60 s 趴下（切回 lounge 首格），槽 1799 与槽 0 位置/朝向/帧/速度全同 → 循环无痕
  - 种子只改第 7 段的目标点/顺序/动作/左右方向/开场朝向；六格段（1–6）固定，保证“照 PR 的剧情和形象”。
  - 动作切换一律落在步周期边界或停顿帧，避免半步截断。
- 所有常量集中在 `kAkamugiPhysics` 一张表（步幅、T_cycle 窗、a_max、g、跳高、边界 margin、活动时长范围）。

### 4.3 SpringBoard 侧：一个 64 pt 容器 + 3 条轨

- `container.view.layer`：`contents = 图集 CGImage`、`contentsScale = 3`、`contentsRect = cell0`。
  - 轨 1 `contentsRect`：`CAKeyframeAnimation`，`calculationMode = kCAAnimationDiscrete`，`values` = 1800 个指针指向 160 个共享 cell NSValue
    （每槽一个 cell 索引，`arrayWithObjects:count:` 一次建数组）；`duration=60`、`repeatDuration=1e9`。均匀分布 = 正好 30 fps，无需 keyTimes。
  - 轨 2 `position`：`CAKeyframeAnimation` + `path`（每 2 槽 1 点 = 900 点 @15 fps，线性插值误差 <0.15 pt）；`duration=60`、重复。
  - 轨 3 镜像：`CAKeyframeAnimation(keyPath="transform.scale.x")`，`calculationMode=discrete`，`values=[1,−1]`，`keyTimes=[掉头时刻…]`，`duration=60`、重复。
  - 落地挤压 v7.0 不做（PR 帧自带压缩）；要加时放内嵌 `body` 层，避免和镜像抢 `transform.scale.x`。
- 3 个 FX `UIImageView` + 单/双/三指 `UITapGestureRecognizer`（v6.0 设计不变）；FX 帧改回 bundle 小 PNG（`imageWithContentsOfFile:` 18 次），
  不再走运行时 PNG 字节推送。先只挂 keyWindow 一个宿主（3 个手势）；实测稳再加第二个。
- reveal：三条轨 + `setHidden:NO` 同一事务，随后 0.4 s `mugi-phase-3-checkin`（沿用）。
- 收走：`RCDuoRunHideOverlay` 不动（隐藏 + 摘 3 个手势）。
- 删除：`RCDuoMugiBuildAkamugiPortrait` 及 v6.0 的 `RCDuoAkamugi*` 构建函数、旧 500 槽 film 生成器（`kRCDuoIdleClips` 等死代码）。
  保留：window/container 建立、种子折叠、hide、日志骨架。
- 新日志：`RC DUO AKAMUGI b=film cells=160 slots=1800 fps=30 flips=.. hops=..`；`overlay=PASS mode=akamugi-film ... akamugi=1 fx=1`。

### 4.4 调用预算（估算，80 B/次 spill）

| 项 | 次数 |
| --- | ---: |
| window/view/字符串/retain 杂项 | ~60 |
| 图集：路径表 + imageWithContentsOfFile + CGImage + setContents | ~6 |
| 160 格 cell CGRect（写 5.1 KB = 64 次 + 160 次 valueWithBytes） | ~224 |
| contentsRect：1800 指针写 14.4 KB（180）+ arrayWithObjects + 动画 | ~190 |
| position path：900 点写 14.4 KB（180）+ CGPath + 动画 | ~186 |
| 镜像 keyTimes（约 25–40 次掉头，每次 ~4 次） | ~120 |
| FX：18 帧 bundle 加载 + 3 view + 3 手势 + assoc | ~90 |
| 其他 | ~30 |
| 合计 | ≈ 900 上限，估 860 |

v5.7 实机 ~900 次 / 11.3 s → 同量级。超 12 s 就降 24 fps（1440 槽）或 position 改 10 fps。

## 5. 里程碑（每步有可看的产物）

- **M0 素材换头**：两个头文件替换为 PR 头部 3f5bed97 原字节；核对 clip 表（frames/nodes/新增 MGVRun、ComicPanels）；
  用绘制工具出六格 + walk/trot/run 对照拼图，与 PR Preview.svg 并排看。
  验收：拼图同形象；旧快照引用清零；编译过。
- **M1 图集工具**：`tools/gen_akamugi_atlas.m` + cell 清单 + 18 张 FX PNG；CI 资源校验从“无 PNG”改为“图集 sha256 固定、只能由工具生成”。
  验收：16×10 图集产出、每格 192 px、透明底；体积/解码数字上报。
- **M2 物理 + 行为 + 预览**：`RCDuoAkamugiSim`（纯函数：seed,W,H → 槽表）；单测；`tools/akamugi_preview.html`（读槽表 + 图集在浏览器播 60 s，可慢放/画网格）调步态、跳高、配比。
  验收：预览“活”；单测全绿；参数表交岚过目。
- **M3 RemoteCall 装配**：删 portrait 构建，装图集 + 3 轨 + FX/手势；桩计数 ≤ 900；
  macOS CoreAnimation 回放测试（AppKit run loop 里装同样三条轨，取 t=0.2/5.0/12.5/30.7/59.9 的 presentation 值对槽表）；
  静态审计更新。
  验收：桩计数、CA 回放断言、审计全过。
- **M4 构建 + 真机**：CI m15 出 IPA v7.0 / build 70；真机 放出→看 60 s→收走 ×3，记 setup_ms/日志；按观察调一次（7.1）。
  验收：无崩溃/watchdog；表现与预览一致；收走干净。
- **M5 收尾**：SHIBA.md v7.0 段、relnotes、push、release。

## 6. 测试清单

1. host 单测 `akamugi_check.c`：cell 合法；位置在边界内；|a| ≤ 61；步态期 `∫v dt == stride·Δphase ±0.05 pt`；跳的 y 曲线符合 g；接缝槽 1799→0 一致；
   覆盖 run/jump/sniff/sit/scratch/lounge/drowsy/sleep/snack；同动作不连播；时长正好 60.000 s。
2. 预览 HTML：60 s 播放 + 慢放 + cell 网格（人眼验收）。
3. macOS CA 回放：三条轨的 presentation 值 vs 槽表。
4. 静态审计：新日志串在、portrait 构建串不在、图集哈希固定、桩调用计数 ≤ 900。
5. 真机：放出 PASS / `RC DUO AKAMUGI b=film …` / `overlay=PASS mode=akamugi-film … setup_ms=` / 收走 `RC DUO HIDE … found=1 hidden=1 gestures_removed=3`；3 连测。

## 7. 风险与回退

- **CA `path` 时间假设**（无 keyTimes 时每点等时）：M3 回放先证；不等时 → 分段 path 动画串 beginTime，或 values+keyTimes 分块。
- **1800 元素 contentsRect 数组性能**：卡就降 24 fps（1440）/20 fps（1200）。
- **图集体积/解码**：超 4 MB 或解码 > 0.3 s → 减到 128 格（16×8）或 2 张图集。
- **行为不够活**：只在预览里调 T_cycle 窗、a_max、跳高、休息时长，不动架构。
- **真机 setup > 12 s**：先砍 FX 帧 6→4、position 10 fps；保底 24 fps。
- **已知小瑕疵**：jump 帧里自带的地面影子会随容器升空（画在 64 pt 画布内）；滞空时影子已缩到 0.08 透明度，可接受；嫌弃就 7.1 加独立影子层。
- **回退**：改动集中在 film builder + 图集工具；v6.1 在 git 里，可整体回滚。

## 8. 文件与版本

- `demo/app/MugiVector/{MugiVector.h,MugiVectorData.h}` ← PR 头部原样
- `tools/gen_akamugi_atlas.m`（新）、`demo/app/akamugi_film.png`、`demo/app/akamugi_fx_*.png`（新）
- `demo/app/remotecall/duo_milestone.m`：删 portrait/旧 film；加 `RCDuoAkamugiSim` + film builder；FX 改 bundle 加载
- `.github/workflows/build-shiba-ipa*.yml`、`demo/tests/audit_static.py`、`tools/akamugi_preview.html`（新）
- `SHIBA.md` v7.0 段；版本 7.0 / build 70

## 9. 不做的事（边界）

- 不做点哪走哪、拖拽、跟着手指：install 之后没有回传通道；点击只触发 hearts/stars/notes。
- 不做运行时 AI / 障碍绕行 / 图标避让（透明窗口盖在桌面之上，狗从图标上走过）。
- 不发声、不多狗、不跨重启记路线（种子每次安装不同）。
