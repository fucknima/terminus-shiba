# 赤麦 · Akamugi

![赤麦正面坐姿、招手、散步、侧卧和邀玩](Preview.svg)

赤麦正对着你坐下，前爪平平落地，尾巴搭在左后腿旁边。耳尖圆钝，眼睛眯成两道细细的杏仁，嘴角向上弯。脸颊下方的奶油色毛领一直延伸到胸口，身上没有配饰。

主图是 8 秒的 `sit` 循环。它先转耳朵，再移开视线、轻轻歪头，回过头时眼睛眯得更细，鼻尖跟着动两下。右侧依次是招手、散步、侧卧和邀玩。预览里的背景仅用于展示，素材自带透明底。

## 直接接入 Core Animation

[原生头文件](../../demo/app/MugiVector/MugiVector.h) 与 [矢量数据](../../demo/app/MugiVector/MugiVectorData.h) 放在同一个目录。下面示例从 `demo/app` 的一个 Objective-C 或 Objective-C++ 文件调用。链接 Foundation、CoreGraphics 和 QuartzCore 即可，无需解析 JSON 或加载图片。建议只在一个实现文件中引入头文件，避免重复编译静态表。

```objc
#import "MugiVector/MugiVector.h"

// 在主线程创建一次，保留 pet 供后续切换动作。
CALayer *pet = MGVMakeLayer(64, self.view.traitCollection.displayScale,
                            MGVSit, NO, MGVLoop);
if (pet) {
    pet.position = CGPointMake(CGRectGetMidX(self.view.bounds),
                               CGRectGetMidY(self.view.bounds));
    [self.view.layer addSublayer:pet];
}
```

只在状态变化时切换。下面每行都是独立的调用示例。

```objc
MGVPlay(pet, MGVPortrait, NO, MGVLoop);        // 轻量正面坐姿，13 个形状层
MGVPlay(pet, MGVWalk, YES, MGVLoop);           // 向左走，NO 表示向右
MGVPlay(pet, MGVWave, NO, MGVOnce);            // 招手一次
MGVPlay(pet, MGVSleep, NO, MGVStill);          // 熟睡代表帧，适合减少动态效果
MGVPresent(pet, MGVTrot, NO, MGVStill, 0.25);  // 取小跑周期的 1/4 处
```

轻量版 `MGVPortrait` 的 13 个具名形状层共同表现呼吸、耳朵转动、眨眼、鼻尖微动、歪头和扫尾。完整版 `MGVSit` 把眼神、眼睑、口鼻、下颌、舌头和毛色分区单独处理。原来的侧卧动作仍然可用 `MGVLounge` 播放。走路和小跑用不同的着地时序，前后腿各有两段关节，脚掌在摆动时单独翻转。

在已有的点击回调里可以用以下三行。每只宠物自己保存一个 `MGVClip previous`，初值为 `MGVClipCount`。内置 12 种反应，相邻两次不会相同。

```objc
MGVClip next = MGVNextReaction(previous);
if (MGVPlay(pet, next, NO, MGVOnce)) previous = next;
CFTimeInterval seconds = MGVDuration(next);
```

单次播放结束时留在该片段的首尾姿势。需要回到待机时，可用宿主已有的动作调度，在 `seconds` 后切回 `MGVSit`。如期间收到新动作，应忽略上一次的结束事件。特效可以放到另一个同尺寸的层上独立播放。

- 画布为 64 × 64 点，路径、描边和关节随尺寸一起缩放。修改宿主尺寸后重选一次动作即可。
- 动作切换只替换本库自己的子层。宿主的位置、变换、其他子层和动画均保留。移动由宿主控制。动画交给 `CAKeyframeAnimation`，无需逐帧调用，也不启动定时器。
- `MGVClipNamed("mugi_walk")` 和 `MGVClipNamed("walk")` 返回同一枚举。未知名称返回 `MGVClipCount`。
- `MGVShowSlot(pet, n)` 按仓库原有 48 个槽位取矢量静帧。0–17 为姿势，18–23 左行，24–29 右行，30–47 依次为爱心、星星和音符。连续走路推荐直接播放 `MGVWalk`。
- 纯 C 可以只引入 `MugiVectorData.h`。从 `MGVClips` 取得节点和轨道起点，`MGVNodes` 按父节点优先排列。`content >= 0` 指向画笔，负值对应 `firstTrack - 1 - content`。绘制命令为移动、直线、三次贝塞尔和闭合。空轨道表示该片段不使用这个分组。

## Lottie 片段

六个文件使用同一套路径和关键帧，均为 30 fps。每个片段带同名 marker，`tm` 为起始帧，`dr` 为持续帧数。只循环所选区间即可。不同动作之间的切换由宿主决定。

| 文件 | 可选片段 |
| --- | --- |
| [portrait.json](Lottie/portrait.json) | `portrait` 轻量正面坐姿 |
| [lounge.json](Lottie/lounge.json) | `lounge` 侧卧待机 · `listen` 侧耳听 · `relax` 放松 · `drowsy` 打盹 · `sleep` 熟睡 · `yawn` 哈欠 · `butterfly` 蝴蝶落鼻 · `cuddle` 抱玩具 |
| [sit.json](Lottie/sit.json) | `sit` 正面坐姿 · `tilt` 歪头 · `wave` 招手 · `beg` 拜拜 · `smile` 笑 · `pet` 摸头 · `scratch` 挠脸 · `snack` 啃零食 · `lick` 舔鼻 |
| [stand.json](Lottie/stand.json) | `stand` 站立 · `walk` 散步 · `trot` 小跑 · `bow` 邀玩 · `sniff` 嗅闻 · `jump` 跃起 · `fetch` 叼球 |
| [belly.json](Lottie/belly.json) | `belly` 翻肚踢腿 |
| [effects.json](Lottie/effects.json) | `hearts` 爱心 · `stars` 星星 · `notes` 音符 |

## 修改与验证

在 [front.mjs](src/front.mjs) 调整正面坐姿和轻量版，两者共用脸部轮廓、前腿和胸毛路径。其他姿态见 [character.mjs](src/character.mjs)，共用部件见 [shapes.mjs](src/shapes.mjs)，关节和动作节奏见 [motion.mjs](src/motion.mjs)。仓库已包含生成结果。只有修改或拆分素材时才需要 Node.js，生成脚本只用内置模块。在仓库根目录运行以下命令。

```sh
node art/Mugi/export.mjs                         # 同步原生数据、Lottie 和预览
node art/Mugi/export.mjs --split /tmp/akamugi   # 可选，每个动作单独一个 JSON
bash art/Mugi/Tests/verify.sh                    # 校验生成结果、轮廓、循环和索引
```

在装有 Xcode 的 macOS 上，校验脚本还会用 iOS SDK 检查 Objective-C 和 Objective-C++ 语法，在 macOS 本地绘制正反两个朝向，并检查图层数量、静帧切换和随机反应。测试不构建 App。素材不接管宿主的手势、移动或生命周期。
