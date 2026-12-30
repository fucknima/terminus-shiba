# Akamugi v7 film — 协作契约（lead 定稿）

所有路径相对仓库根 `/root/terminus-shiba`。**只改自己名下的文件**，别碰别人的。
机器注意：`/tmp` 是满的（tmpfs 0 剩余）。编译/临时文件用 `TMPDIR=/root/work/plan` 或自己的 `/root/work/<名字>/`。
不要 git commit / push（lead 统一做）。

## 0. 背景一句话

v7 = 把 PR #1 最新头部（commit `3f5bed97f9d47d64d0745c8abbea0eeb9881d0e1`）的赤麦（Akamugi）矢量按 3×
渲染进 16×10 图集，再由宿主机上一条 60 s / 30 fps 的“物理影片”驱动 SpringBoard 里一个 64 pt 容器：
`contentsRect` 翻页 + `position` 路径 + `transform.scale.x` 镜像。详见 `PLAN-v7-living-dog.md`。

## 1. 文件归属（owner）

| owner | 文件 |
| --- | --- |
| **A 美术/图集** | `demo/app/MugiVector/MugiVector.h`、`demo/app/MugiVector/MugiVectorData.h`（换成 PR 头部原字节）、`tools/akamugi_render.py`（+它用的 C dumper）、`demo/app/akamugi_film.png`、`demo/app/akamugi_fx_*.png`（18 张）、`tools/akamugi_atlas_report.json` |
| **B 物理/影片** | `demo/app/remotecall/akamugi_film.h`（header-only 模拟器）、`tools/akamugi_check.c`、`tools/akamugi_dump.c`、`tools/akamugi_preview.html` |
| **C SpringBoard 装配** | `demo/app/remotecall/duo_milestone.m`（只此一个文件） |
| **D 工程/CI** | `demo/Demo.xcodeproj/project.pbxproj`、`.github/workflows/build-shiba-ipa.yml`、`.github/workflows/build-shiba-ipa-m15.yml`、`demo/tests/audit_static.py`、`demo/app/content_view.swift`、`tools/akamugi_ca_check.m` |
| **lead** | `tools/akamugi_cells.json`（**只读，别改**；有问题告诉 lead）、`PLAN-v7-living-dog.md`、`SHIBA.md`、relnotes、push/CI |

## 2. 图集与 cell 表（A 照它渲染，B/C 照它引用）

`tools/akamugi_cells.json`：atlas = `demo/app/akamugi_film.png`，16 列 × 10 行，每格 192×192 px（RGBA），
总容量 160 格，已用 0..132（133 格），133..159 备用（透明）。

| group | cell 基址 | 格数 | 源帧（clip 帧号） | hold（槽/格） |
| --- | ---: | ---: | --- | ---: |
| walk | 0 | 27 | 0..26 全帧 | 1 |
| trot | 27 | 18 | 0..17 全帧 | 1 |
| run | 45 | 22 | 0..21 全帧 | 1 |
| jump | 67 | 12 | 0,4,8,12,15,18,21,24,27,31,36,42 | 3 |
| sit | 79 | 8 | 0,30,60,90,120,150,180,200 | 3 |
| stand | 87 | 4 | 20,90,160,210 | 4 |
| sniff | 91 | 8 | 2,20,38,56,74,92,110,131 | 3 |
| scratch | 99 | 4 | 10,40,70,100 | 3 |
| lounge | 103 | 8 | 0,43,86,129,172,215,258,295 | 4 |
| drowsy | 111 | 4 | 24,84,142,189 | 5 |
| sleep | 115 | 4 | 20,90,160,232 | 6 |
| snack | 119 | 6 | 4,28,54,82,110,142 | 4 |
| bow | 125 | 4 | 8,34,68,98 | 3 |
| yawn | 129 | 4 | 10,44,80,118 | 3 |

- cell 索引 = `row * 16 + col`，col 左→右、row 上→下；像素原点左上。
- FX 小 PNG：`demo/app/akamugi_fx_{hearts,stars,notes}_{0..5}.png`，64×64 RGBA；源帧见 json `fx` 段。
- FX 动画时长沿用：hearts 0.90 s、stars 0.84 s、notes 1.02 s。

## 3. `demo/app/remotecall/akamugi_film.h`（B 写；C include）

header-only、纯 C、可被 gcc（C）与 clang ObjC 编译；不要 UIKit/Foundation。必须以 `#ifndef` 保护。

```c
#define AKA_ATLAS_COLS 16
#define AKA_ATLAS_ROWS 10
#define AKA_ATLAS_CELLS 160
#define AKA_FILM_FPS 30
#define AKA_FILM_SLOTS 1800          /* 60 s */
#define AKA_FILM_DURATION 60.0

/* cell 基址（= tools/akamugi_cells.json） */
enum {
    AKA_CELL_WALK = 0,    AKA_WALK_CELLS = 27,
    AKA_CELL_TROT = 27,   AKA_TROT_CELLS = 18,
    AKA_CELL_RUN = 45,    AKA_RUN_CELLS = 22,
    AKA_CELL_JUMP = 67,   AKA_JUMP_CELLS = 12,
    AKA_CELL_SIT = 79,    AKA_SIT_CELLS = 8,
    AKA_CELL_STAND = 87,  AKA_STAND_CELLS = 4,
    AKA_CELL_SNIFF = 91,  AKA_SNIFF_CELLS = 8,
    AKA_CELL_SCRATCH = 99,AKA_SCRATCH_CELLS = 4,
    AKA_CELL_LOUNGE = 103,AKA_LOUNGE_CELLS = 8,
    AKA_CELL_DROWSY = 111,AKA_DROWSY_CELLS = 4,
    AKA_CELL_SLEEP = 115, AKA_SLEEP_CELLS = 4,
    AKA_CELL_SNACK = 119, AKA_SNACK_CELLS = 6,
    AKA_CELL_BOW = 125,   AKA_BOW_CELLS = 4,
    AKA_CELL_YAWN = 129,  AKA_YAWN_CELLS = 4,
    AKA_CELLS_USED = 133
};

typedef struct {
    uint16_t cell;   /* 0..159，图集格号 */
    uint8_t flip;    /* 0 = 原生朝向（面右），1 = 镜像（面左） */
    uint8_t event;   /* 保留，恒 0 */
    uint16_t pad;
    float x, y;      /* 容器中心，屏幕点，左上原点 */
} AkaFilmSlot;

typedef struct { int flips, hops, legs; } AkaFilmStats;   /* 可传 NULL */

/* 填满 slots[AKA_FILM_SLOTS]，返回 1 成功 / 0 失败；可重入、无全局状态。 */
int AkamugiFilmBuild(uint32_t seed, float width, float height,
                     AkaFilmSlot *slots, AkaFilmStats *stats);
```

## 4. 槽的语义与影片规格（B 实现；C 直接按槽装 CA）

- 槽 `i` 对应 `t = i/30 s`，`i=0..1799`，循环播放（`duration=60 s`、`repeatDuration=1e9`）。
- 位置 x,y 是容器中心（屏幕点数，左上原点）；x∈[36, W−36]，y∈[36, H−36]（含跳跃槽也算在内，所以跳的基准 y ≥ 92）。
- `flip` 只做整段翻转：换向必须先停稳（stand 格）再翻，不能行进中翻。
- **固定六格剧情（槽号写死）**：
  | 槽 | 秒 | 内容 |
  | --- | --- | --- |
  | 0–89 | 0–3.0 | lounge 循环（`lounge[ (i/4) % 8 ]`）@ home，flip 0 |
  | 90–177 | 3.0–5.93 | run：88 槽 = 4 个 22 步幅；x = home.x + dir·96·(i−90+1)/88；cell = run[(i−90)%22]；flip = dir<0 |
  | 178–252 | | sit 循环 75 槽；x = S = home + dir·96 |
  | 253–324 | | snack 循环 72 槽 |
  | 325–384 | | drowsy 循环 60 槽 |
  | 385–504 | | sleep 循环 120 槽 |
  | 505–540 | | yawn 循环 36 槽（醒） |
  | 541–… | | 自由巡游（见下） |
  | …–1799 | | 走回 home → lounge 循环收尾；**槽 1799 的 cell == 槽 0 的 cell（lounge 基址 103）、flip 0、x/y == home**；接缝连续 |
- `home` 由种子在 `x∈[0.42W,0.58W]`、`y∈[0.48H,0.64H]` 内选（保证 home±96 不出界）；`dir = ±1`（若 S 出界则反号）。
- **巡游（541 → 收尾）**：3–5 段（种子决定目标/顺序/活动），每段：转身停顿(如需要) → 走/小跑/奔跑 → 到点 → 活动或跳。
  - 目标点：屏幕内、距当前 60–260 pt、`|Δy| ≤ 0.5|Δx|`（斜率限）；3×4 区洗牌袋优先、避开最近 2 个点。
  - 步态按距离：<90 walk；90–220 trot；>220 run。标称：walk 步幅 8.5 pt / 周期 27 槽；trot 10 / 18；run 24 / 22。
  - 加/减速：步周期倍率 frac 从 1.35 起线性降到 1.0（12 槽），减速 1.0→1.35（12 槽）；速度 = 步幅·30/周期·frac；phase 每槽 += 1/(周期槽数·frac)；cell = 基址 + floor(phase·格数) mod 格数。
  - 停下：减速完切 stand 格 1–2 槽或直接进活动（动作都在周期边界/停稳处切）。
  - 活动时长（槽）：sit 75 / sniff 48 / scratch 36 / lounge 96 / drowsy 60 / sleep 150 / bow 36 / yawn 36 / stand 24；cell 按 hold 循环。
  - 跳：jump 段 36 槽（12 格×3 槽）；滞空 = 段内槽 9..29，`t=(k-9)/30, T=0.7, lift=0.5·900·t·(T−t)`，`y = baseY − lift`（最大 ≈55 pt）；原地跳；每次跳前 baseY≥92；每 60 s 至少 1 次，最多 2 次。
  - 收尾：规划到某个不晚于槽 ~1700 的点后回 home（walk 优先；远则 trot，时间不够就用 run），到 home 后停稳、flip=0、进 lounge 循环；lounge 循环相位对齐使槽 1799 落在 lounge 第 0 格（`cell == 103`）→ 接回槽 0。
  - 禁止：越界；瞬移（跳的滞空除外，单槽位移 > 1.5 pt 只允许出现在 jump 滞空/落地槽）；行进中 flip；相邻两段同一活动；run 在离边界 < 30 pt 时朝边界跑。
- `stats`: `flips` = 0..1799 内 flip 翻转次数（不含接缝）；`hops` = jump 段数；`legs` = 巡游段数。
- 种子 0 也要有确定性输出（xorshift/LCG 自建，别用 rand()）。

## 5. C（`duo_milestone.m`）要做的

- 顶部 `#import "../MugiVector/MugiVector.h"` 改为 `#include "akamugi_film.h"`（不再用 MugiVector）。
- 整段删除：v5.x 的 `RCDuoMugiFilm` / `kRCDuoIdleClips` / `kRCDuoMugi*Steps` / `RCDuoMugiBuildFilm*` / `RCDuoMugiBodyMatrix*` / `RCDuoMugiEmit*` / `RCDuoMugiClipPose/Lift*` 等；v6.0/v6.1 的 `RCDuoAkamugi*`（Style/Shape/ParseBrush/MakeShapeLayer/MakePlainLayer/AddTransformAnimation/AddPositionAnimation/BuildAkamugiPortrait/RenderEffectPNG/Draw*/CreateBrushPath）与 `RCDuoMugiVectorRig`、`RCDuoVectorAddAnim`、`RCDuoAkamugiSampleFrames`、`RCDuoMugiNumberDouble`（若只被这些用）、`RCDuoPET_*` 旧常量里只服务旧 film 的。
  删之前 `grep` 全文件确认没有别处引用（别留悬空调用）。
- 保留并继续用：`RCDuoMugiSetup`、`RCDuoMugiMsg`、`RCDuoMugiString`、`RCDuoMugiSeedAtOf`、`RCDuoMugiSetDouble`、`RCDuoMugiNewArray/ArrayAdd/ArrayFromObjects`、`RCDuoMugiSetViewRect`、`RCDuoMugiMakePointValue`、`RCDuoMugiMakeStructValue`、`RCDuoMugiSetLayerRect`、`RCDuoMugiSetLayerPoint`、`RCDuoMugiRetain`、window/container 建立、隐藏旧窗口扫描、手势/关联数组、hide 路径（`RCDuoRunHideOverlay`）、`RCDuoMugiOverlay` 函数签名与 porgress 回调。
- 新 film builder（`RCDuoAkamugiFilm` / 直接把 `RCDuoMugiOverlay` 中段换掉均可）：
  1. `AkaFilmSlot *slots = malloc(1800*sizeof)`, `RCDuoAkamugiFilm` 调 `AkamugiFilmBuild(seed, screenWidth, screenHeight, slots, &stats)`；失败报错。
  2. 路径表（照 v5.7 `RC_PET_PATH` 写法，app 进程里 `NSBundle.mainBundle pathForResource:`）：
     `akamugi_film` ofType `png`；18 张 FX：名字 `akamugi_fx_hearts_0` … `akamugi_fx_notes_5`。字符串表总长 < 0x2000（`setup.buffer` = `RCDuoOverlayTableMax` 0x2000）。
  3. `arrayBuffer` malloc 从 0x2000 改 **0x5000**（最大写 14416 B + 176 B spill 余量）。
  4. 图集：target 内 `imageWithContentsOfFile:`（路径字符串）→ `CGImage` → containerLayer `setContents:`；`setValue:forKey:@"contentsScale"` = 3（`numberWithInt:3`）；`contentsRect` 初始 = cell0 的 CGRect（`RCDuoMugiSetLayerRect` + key `"contentsRect"`，照 v5.7）。
  5. 133 个 cell NSValue：对 c=0..132：把 CGRect（col/16, row/10, 1/16, 1/10）写成 32 B 到 arrayBuffer + `valueWithBytes:objCType:offsetCGRect` → cellValues[c]（写 133×32=4256 B 先整块 write）。
  6. `contentsRect` 离散轨：指针数组 `[slots[i].cell]` 1800 项（14400 B write）→ `+[NSArray arrayWithObjects:count:]` → `CAKeyframeAnimation animationWithKeyPath:@"contentsRect"`，`setValues:`，`calculationMode` 用字符串 `"discrete"`（如 `setValue:forKey:` 或 `setCalculationMode:` 传 NSString——用 `RCDuoMugiString` 建 `"discrete"` + `setValue:forKey:@"calculationMode"` 最稳，照 v5.5 修复后的 KVC 写法），`duration` 60.0，`repeatDuration` 1e9，retain。
  7. `position` 路径轨：901 个 CGPoint（`slots[2k]` k=0..899，第 901 个 = slots[0]）→ 14416 B write → `CGPathCreateMutable` + `CGPathAddLines(path, NULL, buffer, 901)` → `CAKeyframeAnimation animationWithKeyPath:@"position"` → `setPath:` → duration 60、repeatDuration 1e9、retain。
  8. 镜像轨：扫描 slots 得翻转时刻（`slots[i].flip != slots[i-1].flip` 的 i，浮点 t=i/1800）；values 交替 `1`（flip0）/`-1`（flip1）的共享 NSNumber（`numberWithDouble:` 经 atof 文本），keyTimes 为 `0, t1, …, tm` 末尾再补 `1.0` 并重复最后一个 value（keyTimes 个数 == values 个数，首 0 尾 1）；`CAKeyframeAnimation keyPath:@"transform.scale.x"`、`calculationMode` `"discrete"`、duration 60、repeat 1e9、retain。（用 `RCDuoAkamugiNumberDoubleValue` 那套 atof 数字写法。）
  9. FX：3 个 UIImageView（照 v5.7：`imageWithContentsOfFile:` 18 张 → `NSMutableArray addObject` 或 `arrayWithObjects:count:` 成 6 元数组 → `setAnimationImages:`；时长 0.90/0.84/1.02（`RCDuoMugiSetDouble` 用 atof 文本常量）；`setAnimationRepeatCount:1`；`setContentMode:1`；frame 64×64；`container addSubview:`）。失败不致命（记 `RC DUO FX b=0 step=…`，不 return NO）。
  10. 手势：只挂一个宿主（`keyWindow`；若 == pet window 或空则退 `firstWindow`），3 个 `UITapGestureRecognizer`（1/2/3 指，target = 三个 FX view，action = `startAnimating`，cancels/delays 关），存 UIApplication 关联数组（照现有代码，但 hostCount 只 1 个）。日志 `RC DUO TAP hosts=%u recognizers=%u`。
  11. reveal：`addAnimation:forKey:` 三条轨（contentsRect / position / transform.scale.x）与 `setHidden:NO` 同一事务；`gRCDuoOverlayWindow = window`；然后 0.4 s `mugi-phase-3-checkin` pause。
  12. 日志：成功后 `RC DUO AKAMUGI b=film cells=133 slots=1800 fps=30 flips=%d hops=%d`；失败 `RC DUO AKAMUGI b=0 step=%s`；PASS 行：
      `RC DUO CALL overlay=PASS mode=akamugi-film window=0x%016llx pose=0x%016llx slots=1800 cells=133 film=1 akamugi=1 fx=1 setup_ms=%.0f`
  13. 预算自查（估算，别超）：总 RemoteCall ≤ ~900 次（80 B/次 spill）。估算方法：write 字节数/80 + 每个 Msg/Dispatch +1。别新增逐槽 NSValue。
  14. 旧 `RCDuoMugiOverlay` 里对 `RCDuoMugiFilm` / `RCDuoMugiBuildFilm` / `RCDuoMugiBodyMatrixIndex` / `RCDuoAkamugi*` 的调用全删；`RCDuoPetFilmSlots`/`offsetFilmSeconds` 等旧常量若仍被用就保留为 60 s。
- 保持 ObjC（.m）语法兼容 clang，别引 C++。

## 6. D 的固定检查串（照此写 audit / workflow）

- duo_milestone.m 必须有：`AkamugiFilmBuild(`、`overlay=PASS mode=akamugi-film`、`film=1 akamugi=1 fx=1`、`RC DUO AKAMUGI b=film cells=133 slots=1800 fps=30`、`RC DUO FX b=shape=1 kinds=3 frames=6`、`RC DUO TAP hosts=`、`imageWithContentsOfFile`、`setAnimationImages:`、`arrayWithObjects:count:`、`CGPathAddLines`、`akamugi_film`、`akamugi_fx_`、`transform.scale.x`、`contentsRect`。
- 必须没有：`RCDuoMugiBuildAkamugiPortrait`、`RCDuoAkamugiRenderEffectPNG`、`RCDuoMugiVectorRig`、`RCDuoMugiBuildFilm`、`kRCDuoIdleClips`、`RC DUO AKAMUGI b=portrait`、`mode=mugi-vector`。
- 仓库资源：`demo/app/akamugi_film.png`（3072×1920）+ 18 张 `demo/app/akamugi_fx_*.png`（64×64）；`demo/app/*.png` 只允许 `akamugi_*`。
- 版本：`MARKETING_VERSION = 7.0;` / `CURRENT_PROJECT_VERSION = 70;`（pbxproj 两处 debug/release 都改）；`content_view.swift` fallback 版本 "7.0"；步骤 7 标题改成 "载入赤麦图集与物理影片"（或类似）。
- pbxproj：19 个新 PNG 加 PBXFileReference + PBXBuildFile + group `app` children + Resources phase（照 v5.2 40fba5c 的写法；ID 用未占用的 `C1000000000000000000003x` / `C2000000000000000000003x`，自己确认不撞）。
- workflows（两份）：去掉“no PNG / vector-only”断言；改成：`test -f "${APP}/akamugi_film.png"`、18 张 fx 在、grep 新串（`RC DUO AKAMUGI b=film cells=133 slots=1800 fps=30`、`overlay=PASS mode=akamugi-film`、`akamugi=1 fx=1`）、版本 7.0/70；再加一步编译并跑 `tools/akamugi_check.c`（`clang -O1 -I demo/app/remotecall tools/akamugi_check.c -o "$RUNNER_TEMP/akamugi_check" && "$RUNNER_TEMP/akamugi_check"`）；m15 卷里 `audit_static.py` 照跑。
- `tools/akamugi_ca_check.m`：macOS AppKit/QuartzCore 小验证（可选、非阻塞）：装同样的 contentsRect 离散 + position path 两条轨，用 NSRunLoop 跑 0.5 s，读 `presentationLayer` 的 contentsRect/position，打印 `CA CHECK ok=…`；不合就 `exit 1`（CI 里先写成非阻塞步骤 `|| true`，等真跑过再收紧）。

## 7. 自检命令

- A：`python3 tools/akamugi_render.py --check`（脚本自己做：格数/尺寸/alpha bbox/sha256）。
- B：`TMPDIR=/root/work/akamugi_b gcc -O2 -I demo/app/remotecall tools/akamugi_check.c -o /root/work/amakugi_check && /root/work/amakugi_check`（自己建目录）。
- C：本地没法编 iOS —— 用 stub 语法检查（把改过的块提出来 + `#include` 桩，或至少 `clang -fsyntax-only` 能过的部分）；lead 集成时也会用 `/root/work/stub.h` 那套再查。
- D：`python3 demo/tests/audit_static.py` 通过（在 A/B/C 落地之后；如果 A 的 PNG 还没生成就先跑其它断言）。

---

# v7.1 修订（lead 定稿，2026-12-29 晚）

真机反馈：只在中带一小块走（y 跨度 7–16%）、同一落点连切最多 7 个动作、硬切无过渡、点击无互动（TAP hosts=1）。
v7.1 改：整屏 2D 巡游 / 一个落点一个动作 / 站立桥过渡 / 行进中跳 / 90 s 影片 / 多宿主手势。图集与 cells 表不变。

## 常量
- `AKA_FILM_SLOTS = 2700`（90 s × 30 fps），`AKA_FILM_DURATION = 90.0`；其他 cell 常量不变（0..132）。
- 影片时长文本表 `offsetFilmSeconds` = `"90.0"`；`arrayBuffer` malloc `0x7000`；`mirrorValues/KeyTimes` 栈数组按 AKA_FILM_SLOTS+2。
- 日志：`RC DUO AKAMUGI b=film cells=133 slots=2700 fps=30 flips=%d hops=%d`（字面量）；PASS 行仍用 AKA_FILM_SLOTS 打印（=2700）；TAP 行 `RC DUO TAP hosts=%u recognizers=%u`（多宿主后 hosts≤8、recognizers=3×hosts）。

## 影片结构（B 实现；槽号写死）
| 槽 | 内容 |
| --- | --- |
| 0–89 | 开场 lounge @ home，flip 0，cell = LOUNGE + ((i/4)%8) |
| 90–93 | stand 桥 4 槽 |
| 94–… | 5–8 段巡游（legs）：[若换向：stand 6 槽] → 直线 leg（可中段插 1 次 jump 36 槽）→ stand 4 槽 → 单个动作 → stand 4 槽 → 下一段 |
| …–~2680 | 收尾：stand 4 → 直线回 home（到达时若 flip≠0 用最后 4 槽 stand 把 flip 归 0）→ stand 4 → lounge 循环（相位对齐：槽 2699 == 槽 0 cell 103、flip 0、home 坐标） |
- home：种子在 x∈[0.20W,0.80W]、y∈[0.30H,0.75H] 选（clamp 后保证在界内）。dir 等初始朝向由第一段目标决定。
- **整屏 2D 巡游**：目标在 `[36, W−36] × [36, H−36]` 均匀抽样（3×4 区洗牌袋防扎堆），距离 80–480 pt，**无斜率限制、无 zigzag**：直线走，朝向按 dx 符号翻（|dx| 很小的竖直段保持当前朝向）。home 只是片头片尾锚点。不设 0.30H–0.70H 的 y 带，不设 0.5|dx| 坡度。
- 步态按距离：<90 walk（8.5 pt/27 槽）、90–260 trot（10 pt/18 槽）、>260 run（24 pt/22 槽）；加速/减速斜坡照旧（frac 1.35↔1.0，12 槽；停步在步周期边界）。
- **一个落点一个动作**：动作块 ∈ {sit 75、sniff 60、scratch 42、lounge 90、snack 72、bow 36、sleep 90（单姿：仅 sleep 连播，不再串 drowsy/yawn）}。落点只做 1 块；块前 ≥3 槽 stand、块后 ≥3 槽 stand（含换向的 6 槽 stand）；相邻两块动作不同；同一动作块不出现两次（sleep/snack 各 ≤1 次；其余冷却 ≥ 750 槽）；任意两块之间的停点距离 ≥ 60 pt。
- **行进中跳**：jump 36 槽（12 格 × 3 槽）插在 leg 中段（该 leg 时长 ≥ 90 槽、y 基准 ≥ 92）；jump 期间 x/y 沿 leg 方向按当前步速继续平移（不换向、不加/减速），滞空槽 9..29 叠 `lift = 0.5·900·t·(0.7−t)`（t=(k−9)/30，y=baseY−lift）；落地帧后继续剩余 leg 的同一步态。90 s 内 1–2 次。jump 不出现在停点/动作前后。
- **过渡**：所有状态切换都经过 stand 桥（4 槽；换向 6 槽；桥的 cell = STAND + ((g+k)/4)%4，g 为全局桥相位计数器）；片头 lounge→stand→走、片尾走→stand→lounge；v7.10 起 sleep 块只播单一 sleep 姿态（4 帧 × hold 22，约 3 秒），不再连续变换 drowsy→sleep→yawn；活动帧动画整体放慢到约 2.5–3.75 fps（hold 9/8/10/11/12/9/22），避免快速跳姿态。
- stats：`flips` = 槽 1..2699 的 flip 变化次数；`hops` = jump 段数；`legs` = 巡游 leg 数（不含返程）。
- 非 jump 槽单槽位移 ≤ 1.5 pt；jump 槽 ≤ 12 pt；边界 `[36,W−36]×[36,H−36]` 所有槽（含滞空）成立；W<160 或 H<160 或 slots==NULL 返回 0；任意合法种子必须闭合（含确定性兜底，兜底也要满足本表）。

## check 断言（B 更新 `tools/akamugi_check.c`）
- 6 种子 × 3 尺寸（402×874、390×844、430×932）：返回 1；2700 槽；cell<133；界内；槽 0–89 lounge（槽 0–3 = cell 103）；接缝 slot2699 == slot0（cell 103、flip 0、|Δpos|<1e-3）；hops∈[1,2]；legs∈[5,8]；flips≥2；动作块 ≥5 且块前后 stand 槽 ≥3；相邻块动作不同；块间停点距离 ≥60 pt；同动作冷却 ≥750 槽；sleep/snack ≤1；无 jump 外位移 >1.5 pt；jump 段 ≤12 pt；flip 只在 stand 或 leg 首槽翻转。
- 步态锁定抽查 ≥200 样本；run/walk 位移等式（按 stride 公式）。
- 整屏覆盖：全槽 x 跨度 ≥ 0.8×(W−72)，y 跨度 ≥ 0.7×(H−72)；3 列×2 行六分区至少踩 4 个（按槽中心）。
- 527 种子 × 3 尺寸扫描 fail=0（含 0、0x9e3779b9、0x51b4a7e3、0xdeadbeef、0x12345678、0xcafebabe、0xffffffff）。

## C（`duo_milestone.m`）v7.1 改动
1. 手势多宿主（恢复 v5.7 做法，参考 `git show 6f429b1:demo/app/remotecall/duo_milestone.m` 的 RC_PET_ADD_HOST 段）：`app.windows` 计数（cap 64）遍历，排除 pet window、隐藏窗、重复；hosts ≤ `RCDuoPetMaxHosts`(8)；每宿主挂 3 个 recognizer（1/2/3 指，target=fxViews[r]，action=startAnimating，cancels/delays 关）；总共 ≤24 个 recognizer 进同一个 `arrayWithObjects:count:` 数组（`RCDuoPetMaxRecognizers`=32）并存 UIApplication 关联；日志 `RC DUO TAP hosts=%u recognizers=%u`；`gestures_removed=` 由 hide 现有逻辑数出（应为 3×hosts）。
2. `arrayBuffer` malloc `0x5000` → `0x7000`。
3. 文本表 `offsetFilmSeconds` `"60.0"` → `"90.0"`；`RC DUO AKAMUGI b=film cells=133 slots=2700 fps=30 flips=%d hops=%d`。
4. 其他常量全部走 `AKA_FILM_SLOTS`/`AKA_CELLS_USED`，无需再硬编码；PASS 行不变（仍打印 slots=%u → 2700）。
5. 改完 `#include "akamugi_film.h"` 不变；block 抽块 clang 语法检查要过；残留旧串（`slots=1800`）清零。

## D（工程/CI）v7.1 改动
- 版本：pbxproj `MARKETING_VERSION = 7.1;`（×2）、`CURRENT_PROJECT_VERSION = 71;`（×2）；content_view fallback `"7.1"`/`"71"`。
- `audit_static.py`：必需串 `RC DUO AKAMUGI b=film cells=133 slots=2700 fps=30`；版本断言 7.1/71；其余 v7.0 断言保留（cells json used_cells=133 等）。
- 两份 workflow：grep 串 slots=1800→slots=2700；PlistBuddy 7.0/70→7.1/71。

---

# v7.2 修订（lead 定稿，2026-12-30）

真机反馈：慢走/跑姿别扭（近侧腿 IK 顶死、走是斜对步序、小碎步、跑步是僵直 dash 画）；点击只出爱心，想「摸一下随机出动作」，要多个预设动作、过渡要好。
v7.2 = 重做 walk/trot/run 步态（art/Mugi 源进仓，改运动学后重新 export）+ 点击换成「反应贴纸」（6 个预设动作，装一次随机抽 3 个，1/2/3 指各一个；贴纸自带 pop-in/out 过渡与不透明底盖住原狗）。

## 1. 步态（A1 负责 `art/Mugi/**` + export + atlas）

- `art/Mugi/{export.mjs,src/*.mjs,Tests/*,README.md}` 来自 PR 头部（已放在/prhead 缓存），提交进仓库；`.gitignore` 加 `art/Mugi/Lottie/`、`art/Mugi/Preview.svg`。
- `films` 改动（motion.mjs）：
  - `stand` 组：`walk:[16,.2]`、`trot:[12,.42]`、`run:[12,.35]`；`dash` 组移除；`run` 仍叫 `run`（nativeOrder 不变、枚举顺序不变）。
  - `run` 改用 stand 骨架 + 四足奔跑（不再用 dash.mjs 的僵直跳姿；dash.mjs 可留作未用代码，别 import 崩）。
- `legs()` / stand 分支重构（数字是硬约束，其它可调但须过检查）：
  - 步幅：walk reach 24（stride 12 pt）、trot 28（14 pt）、run 32（16 pt）——单位 256 空间，stride=reach/2 pt。**reach 不许改**（模拟器按 12/14/16 pt 写死）。
  - 落足次序（offset）：walk 侧对步序 {hind 0, fore .25, hindFar .5, foreFar .75}；trot 对角 {hind 0, hindFar .5, fore .5, foreFar 0}；run 旋转驰步 {hind 0, hindFar .12, foreFar .42, fore .56}（stance ~.30 留滞空）。
  - stance：walk .62、trot .46、run .30；lift：walk 12、trot 16、run 22（单位）。
  - **下蹲量 drop**（body/legs 一起下移，给 IK 让行程）：walk 9、trot 10、run 14（单位）；body bob 幅度上限 walk 2.0、trot 3.2、run 4.5；bob 相位按步态配（walk/trot 2 次/周期，run 1 次/周期）。近侧腿（hind/fore）rest 已经差 75，下蹲后 IK 距离要留余量：**任何帧任何腿 `hypot(foot-hip) ≤ 78.7`（原始队 78.95 会顶死）**。
  - body 姿态：back/chest 小角度 pitch（walk ±1.2°、trot ±2°、run ±3.5°，随步态相位），head 跟随微点，tail 随步态摆（run 抬高飘后），耳朵/舌头 pant 按步态（walk .45、trot .85、run 1）。脚掌 roll 保持 stance 内贴地（已有 counter-rotate）。
  - 加 `tools/akamugi_gait_check.mjs`（node）：对 walk/trot/run 全帧全腿断言 IK 距离 ≤78.7、stance 期足底 x 每帧等速（±0.02 单位）、周期首尾闭合；失败非 0 退出。
- `node art/Mugi/export.mjs` 重新生成 `demo/app/MugiVector/MugiVectorData.h`（+ MugiVector.h 若变）；确认 clip frames = walk 16 / trot 12 / run 12，其余 clip frames 不变。
- `tools/akamugi_cells.json` 已由 lead 改成 v7.2 布局（**只读**）：used_cells=106，walk 0(16)、trot 16(12)、run 28(12)、jump 40(12)、sit 52(8)、stand 60(4)、sniff 64(8)、scratch 72(4)、lounge 76(8)、drowsy 84(4)、sleep 88(4)、snack 92(6)、bow 98(4)、yawn 102(4)；`fx` 段已删。
- `tools/akamugi_render.py` 调整（A1）：去掉 fx 渲染相关（cells.json 已无 fx）；删掉 `demo/app/akamugi_fx_*.png`（18 张）；atlas 重新渲染 16×10 里前 106 格 + 54 透明备用格；报告 `tools/akamugi_atlas_report.json` 同步（bbox 等）；`--check` 要过。渲染后出 walk/trot/run 联络图 + 逐帧小 GIF（/root/work/akamugi_a/ 下）给 lead 看。

## 2. 反应贴纸（A2 做图，C 装配，D 换资源）

- 6 个预设（定名定序）：`sit`(坐) `wave`(招手) `beg`(拜拜) `tilt`(歪头) `scratch`(挠) `belly`(翻肚)。clip 名同名。
- 每个预设 **14 张独立 PNG**：`demo/app/akamugi_react_<name>_<f>.png`（f=0..13；192×192 px RGBA）——共 6×14=84 个文件（不做 sheet：target 里无法传 CGRect 裁剪）。
  - 每帧 = 不透明圆角卡片（覆盖 x,y∈[0.2,63.8]pt、圆角 5pt、奶白填充 #FFF3DC、外框 #522610 1.6pt）+ 狗动作画面（按 0.82 缩放居中，PR 渲染同源），四角不留透明缝（底下的影片狗会被整块盖住）。
  - 帧序列（12 fps，14 帧 = 1.1667 s）：pop-in f0–1（整卡 0.55→0.80 缩放、alpha .6→.9）→ 动作 f2–9（8 帧，从 clip 取自然段，保持自然速度）→ pop-out f10–11（缩回 0.8→0.5、alpha 渐隐）→ 全透明 f12–13（收尾，防止 UIImageView 停在最后一帧）。
  - `tools/akamugi_react.py`：读 `tools/akamugi_react.json`（A2 生成：presets[{name,clip,frames[8],...}]）+ 复用 `tools/akamugi_frames.c` dumper（`<clip> <frame>` 行 → JSONL shapes）+ 复用 `tools/akamugi_render.py` 的 `shapes_to_svg`/`render_svg_png` → 输出 84 张 PNG；可重跑幂等；生成 `tools/akamugi_react.json` 记录每 preset 的 frames、sha256、psd。
  - 注意：贴纸卡片必须完全不透明覆盖（外框外不要留透明边），狗本体在卡片内按 0.82 居中——保证 64pt 容器里贴纸盖住底下的影片狗（墨迹 bbox 4.33..62.33 × 1.67..59.67）。
- C 装配（duo_milestone.m）：
  - 删掉旧 FX 逻辑（`akamugi_fx_%s_%u` 18 路径、FX 视图循环、`RC DUO FX b=shape=1 kinds=3 frames=6`）。
  - 选 3 个预设：host 端用时钟折叠出的自有 RNG（LCG；种子可由 CFAbsoluteTime 微秒/seedClock 再混常量）Fisher-Yates 从 6 个里抽 3 个互不相同 → pick[0..2] 对应 1/2/3 指。
  - 路径表：只放被选 3 个预设的 3×14=42 条 `akamugi_react_<name>_<f>`（+ atlas 1 条）→ 在 app 进程里对每条调 `pathForResource:ofType:@"png"]` 写进 table（总长 ~4.7 KB < 0x2000）。
  - 每个被选 preset：14 次 `imageWithContentsOfFile:`（路径字符串 + image = 2 次调用/张）→ 指针数组经 `RCDuoMugiArrayFromObjects` 成 NSArray（`arrayWithObjects:count:`）→ UIImageView（frame 64×64、contentMode 1、setAnimationImages:、setAnimationDuration: "1.1667"、setAnimationRepeatCount: 1、addSubview container）。
  - 视图变量 fxViews→reactViews 即可；recognizer 逻辑（多宿主、3 指、target=reactViews[r]、action=startAnimating）不动。
  - 日志：成功 `RC DUO REACT b=files=1 presets=6 pick=%d,%d,%d frames=14`；失败 `RC DUO REACT b=0 step=<symbols|path|image|array|view>`（不 return NO，可降级）；TAP 行不变。film 日志字面量 `cells=133`→`cells=106`；PASS 行随 AKA_CELLS_USED。
  - 预算：+~50 次调用 vs v7.1（42 张×2 + 额外 view/array），总 ~1250–1290；若真机 setup >12 s，退路：hosts 8→6 或影片回 60 s。
- D：pbxproj 删 18 个 fx PNG 引用、加 84 张 `akamugi_react_<name>_<f>.png`（脚本生成条目）；audit/workflows：film 日志 `cells=106`、`RC DUO REACT b=files=1 presets=6`、禁止 `akamugi_fx_`、`cells=133`、`RC DUO FX`；资源断言：`demo/app/*.png` = atlas(3072×1920) + 84 张 react(192×192) = 85 张；版本 7.2 / 72；content_view fallback 7.2/72。

## 3. 模拟器（B）
- `AKA_FILM_SLOTS` 仍 2700；cell 基址/`AKA_CELLS_USED` 改 106（见 cells.json）；步态：walk 16 槽/stride 12、trot 12/14、run 12/16；速度 22.5/35/40 pt/s；距离阈值改 <150 walk / 150–320 trot / >320 run；frac 仍 [1.0,1.35]（不过 1.0 上限：不超 nominal）；其余（90 s、单位置单动作、stand 桥、行进跳、收尾接缝、5–8 legs、覆盖断言）照 v7.1 不变。check.c 里 gait lock 期望 stride/frames 改 12/16、14/12、16/12；阈值断言同步；527 扫描 fail=0。
