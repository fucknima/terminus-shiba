# 赤麦 · 六格日常

![趴着侧耳听、跑来、仰头等饭、吃饭、摊开打盹和蜷尾熟睡](Preview.svg)

[打开无字六格预览](Preview.svg) · [连续播放用的 comic.json](Lottie/comic.json) · [原生播放器](../../demo/app/MugiVector/MugiVector.h) · [矢量数据](../../demo/app/MugiVector/MugiVectorData.h)

赤麦趴着听到动静，竖起耳朵跑过来，坐好后仰着头等饭。吃两口，抬头停一下，又把鼻尖埋回碗里。吃饱后它先伸开四肢打盹，再把尾巴卷到鼻尖旁睡着。

预览里的六格并排播放。房间、床垫和边框只在预览里出现。原生图层和 Lottie 保留透明背景、脚下的影子和各动作需要的道具。角色没有背带，也没有文字、对话框或水印。

## 六格顺序

直接加载 [comic.json](Lottie/comic.json) 即可按顺序播放六个片段。合计 1,183 帧，约 39.43 秒。奔跑连续迈步四轮。需要单独选动作时，可以用下面的枚举或 marker。

| 画面 | 原生枚举 | Lottie marker | 起始帧 | 持续帧数 |
| --- | --- | --- | ---: | ---: |
| 趴卧侧耳 | `MGVLounge` | `lounge` | 0 | 300 |
| 腾空跑来 | `MGVRun` | `run` | 300 | 88 |
| 仰头等饭 | `MGVSit` | `sit` | 388 | 210 |
| 低头吃饭 | `MGVSnack` | `snack` | 598 | 150 |
| 侧躺打盹 | `MGVDrowsy` | `drowsy` | 748 | 195 |
| 蜷尾熟睡 | `MGVSleep` | `sleep` | 943 | 240 |

## 在本地视图上播放

将 `MugiVector.h` 和 `MugiVectorData.h` 放在同一目录。以下示例从 `demo/app` 的一个 Objective-C 或 Objective-C++ 实现文件调用。链接 Foundation、CoreGraphics 和 QuartzCore。原生播放不需要装入 JSON 或第三方库。

```objc
#import "MugiVector/MugiVector.h"

// 在主线程创建一次，保留 pet 供后续切换动作。
CALayer *pet = MGVMakeLayer(64, self.view.traitCollection.displayScale,
                            MGVLounge, NO, MGVLoop);
if (pet) {
    pet.position = CGPointMake(CGRectGetMidX(self.view.bounds),
                               CGRectGetMidY(self.view.bounds));
    [self.view.layer addSublayer:pet];
}
```

只在切换动作时调用。下面每行都是独立示例。

```objc
MGVPlay(pet, MGVPortrait, NO, MGVLoop);        // 第一格的 13 个形状层轻量版
MGVPlay(pet, MGVRun, NO, MGVLoop);             // 奔跑
MGVPlay(pet, MGVWalk, YES, MGVLoop);           // 镜像散步
MGVPlay(pet, MGVWave, NO, MGVOnce);            // 招手一次
MGVPlay(pet, MGVSleep, NO, MGVStill);          // 蜷睡静帧
MGVPresent(pet, MGVTrot, NO, MGVStill, 0.25);  // 小跑周期的 1/4 处
```

原生代码按六格顺序播放时，`MGVComicPanels` 数组和 `comic.json` 时间一致。由宿主在每格开始时选一次动作，下一格到来时替换即可。单独播放 `MGVRun` 的一轮是 22 帧。

```objc
if ((unsigned)index < MGVComicPanelCount) {
    MGVComicPanel panel = MGVComicPanels[index];
    MGVPlay(pet, panel.clip, NO, MGVLoop);
    CFTimeInterval seconds = (double)panel.frameCount / MGVFPS;
    // 用 seconds 安排下一次切换。
}
```

在已有的点击回调中可以从 14 种反应里随机挑选，相邻两次不会相同。每只宠物保存一个 `MGVClip previous`，初值为 `MGVClipCount`。

```objc
MGVClip next = MGVNextReaction(previous);
if (MGVPlay(pet, next, NO, MGVOnce)) previous = next;
CFTimeInterval seconds = MGVDuration(next);
```

单次播放结束时停在该片段的首尾姿势。需要回到待机时，用宿主已有的调度在 `seconds` 后切回 `MGVLounge`。期间收到新动作时，忽略上一个结束事件。特效可单独在另一个同尺寸图层上播放。

- 画布为 64 × 64 点。路径、描边和关节随尺寸一起缩放。修改宿主尺寸后重选一次动作即可。
- 替换动作只更新本库自己的子层。宿主的位置、变换、其他子层和动画均保留。动画交给 `CAKeyframeAnimation`，无需逐帧调用或定时器。移动、手势和生命周期由宿主控制。
- 原有 29 个动作编号不变，追加 `MGVRun`。`MGVClipNamed("mugi_walk")` 与 `MGVClipNamed("walk")` 等价。未知名称返回 `MGVClipCount`。
- `MGVShowSlot(pet, n)` 兼容原有 48 个槽位。0–17 为姿势，18–23 左行，24–29 右行，30–47 依次为爱心、星星和音符。
- 纯 C 可以只引入 `MugiVectorData.h`。从 `MGVClips` 取得节点和轨道起点，`MGVNodes` 按父节点优先排列。`content >= 0` 指向画笔，负值对应 `firstTrack - 1 - content`。空轨道表示该片段不使用这个分组。

## 选用 Lottie 文件

六个原有文件的 marker 名称与顺序保留。动作时长有调整，按 `tm` 和 `dr` 读取帧区间。所有动画均为 30 fps，只有矢量形状、描边、填色与关键帧。

| 文件 | 可选片段 |
| --- | --- |
| [lounge.json](Lottie/lounge.json) | `lounge` 趴卧 · `listen` 侧耳 · `relax` 放松 · `drowsy` 侧躺打盹 · `sleep` 蜷睡 · `yawn` 哈欠 · `butterfly` 蝴蝶落鼻 · `cuddle` 抱球 |
| [sit.json](Lottie/sit.json) | `sit` 仰头坐 · `tilt` 歪头 · `wave` 招手 · `beg` 拜拜 · `smile` 笑 · `pet` 摸头 · `scratch` 挠脸 · `snack` 吃饭 · `lick` 舔鼻 |
| [stand.json](Lottie/stand.json) | `stand` 站立 · `walk` 散步 · `trot` 小跑 · `bow` 邀玩 · `sniff` 嗅闻 · `jump` 起跳 · `fetch` 叼球 · `run` 奔跑 |
| [portrait.json](Lottie/portrait.json) | `portrait` 轻量趴姿 |
| [belly.json](Lottie/belly.json) | `belly` 翻肚踢腿 |
| [effects.json](Lottie/effects.json) | `hearts` 爱心 · `stars` 星星 · `notes` 音符 |

## 修改与验证

[角色索引](src/character.mjs) 按姿态引用各自的路径。绘制工具在 [shapes.mjs](src/shapes.mjs)，节奏和关节在 [motion.mjs](src/motion.mjs)，连续播放顺序在 [lottie.mjs](src/lottie.mjs)。修改时在仓库根目录运行以下命令，生成脚本只用 Node.js 内置模块。

```sh
node art/Mugi/export.mjs                         # 同步原生数据、Lottie 和六格预览
node art/Mugi/export.mjs --split /tmp/akamugi   # 可选，拆成 30 个独立 JSON
bash art/Mugi/Tests/verify.sh                    # 验证时间轴、轮廓、首尾和数据索引
```

在装有 Xcode 的 macOS 上，脚本还会用 iOS SDK 检查 Objective-C 和 Objective-C++ 语法，在 macOS 本地绘制左右两个朝向并核对轻量版图层数量。测试不构建 App。
