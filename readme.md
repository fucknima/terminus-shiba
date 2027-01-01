# 二狗 · 桌面柴犬（ErGou）

二狗是一只住在 iOS SpringBoard 里的桌面柴犬：

- 基于 [Terminus](https://github.com/Revealer-team/Terminus) 的 ANE 内核读写与 SpringBoard RemoteCall；
- 用一个 64 pt 的 `UIWindow` 和三条锁在同一时钟上的 `CAKeyframeAnimation` 轨道，播放 **90 秒 / 30 fps / 2700 槽**的物理烘焙矢量影片（16×13 图集、200 格）；
- 会自己散步、小跑、奔跑、坐下、趴下、打盹、睡觉、伸懒腰、嗅闻、作揖、招手、舔爪、讨摸摸；动作之间用同一套索具的矢量过渡帧衔接，不会硬切；
- 轻点桌面的二狗会在头顶弹出俏皮气泡（6 组预设、84 张 PNG）；
- 狗跑在 SpringBoard 里，不依赖 App 前台常驻，关掉 App 也会继续活动。

当前正式版：**1.0（build 96）**  
应用 Bundle ID：`com.er.gou`（小组件 `com.er.gou.widgets`）  
目标设备：iPhone 18 Pro（`iPhone19,2`）/ iOS 27.0.1（`24A446`）  
发布：`v1.0`

> 仓库同时保留了 Terminus 的其他目标构建代码（`demo/app/demo_target.m`），但 1.0 只在 iPhone 18 Pro / 24A446 上做过完整设备验证。

## 使用

1. 安装未签名的 `ErGou-unsigned.ipa`（按你平时的方式签名/安装）。
2. 打开“二狗”。首次使用需要**内核缓存**（约 23 MB）：
   - 点“下载内核缓存”，App 按 `hw.machine + kern.osversion` 从 `kernelcaches` release 的清单匹配并下载；
   - 清单没有对应条目时，自行寻找 `kernelcache.<machine>-<build>`，放进“文件”App 的“我的 iPhone → 二狗”，再点“从文件导入”。
3. 内核缓存就绪后点 **“放二狗出去”**。几秒后二狗会出现在桌面上；轻点它会有气泡。
4. 想收回来点 **“收走二狗”**。收走会移除互动、清空窗口内容并释放 SpringBoard 侧内存。
5. 如果启动失败或收走失败，建议重启手机后再试一次。

放/收过程中请保持屏幕亮着；App 会用后台任务、静默音频和灵动岛 Live Activity 保住这次远程调用。

## 内核缓存

内核缓存不打包进 IPA（避免安装包多 23 MB，也方便按机型分发）。`kernelcaches/manifest.json` 是唯一清单：

- release tag：`kernelcaches`，资产 `manifest.json` 与 `kernelcache.iPhone19.2-24A446`；
- 当前条目：`iPhone19,2` / `24A446`，23,847,493 字节，SHA-256 `ce84f1d4f833d8a92a08f82f24f1d89d990d6f380870f08b60627ef45f7f6b33`；
- App 自动把缓存存到 `Documents/kernelcache.<machine>-<build>`，同时在 `Documents` 保存 `krw-process-layout.plist` 与 `krw-slide-cache.plist`；iOS 清空 `Library/Caches` 不会影响下一次启动。

## 仓库结构

```
demo/                 iOS App（SwiftUI 界面 + Objective-C 装配 / 内核调用）
  app/                App 源码、资源、图集、84 张气泡 PNG、小组件
  Demo.xcodeproj      工程（Bundle ID: com.er.gou）
  tests/audit_static.py  静态不变量检查
sources/              Terminus 内核层（kaslr / krw / kpf / transport）
resources/            ANE HWX 模板
third_party/          libgrabkernel2、partial
tools/                图集/气泡/过渡帧生成与宿主检查工具
art/Mugi/             Akamugi 柴犬矢量源（动作、索具、导出脚本）
docs/experience.md    从早期版本到 1.0 的全部经验汇总
kernelcaches/         内核缓存清单与说明
```

## 构建与验证

GitHub Actions：

- `.github/workflows/build-shiba-ipa.yml`：push 到 `main` 时运行 `audit_static.py`、`akamugi_check.c`（527 seeds × 3 屏幕尺寸）、构建未签名 Demo、校验 bundle 内容、打包 `ErGou-unsigned.ipa` 并发布 `vX.Y` release；
- `.github/workflows/build-shiba-ipa-m15.yml`：macOS 15 手动兜底构建（只上传 artifact）。

本地可用：

```bash
python3 demo/tests/audit_static.py
clang -O1 -I demo/app/remotecall tools/akamugi_check.c -o /tmp/akamugi_check && /tmp/akamugi_check
python3 tools/akamugi_render.py --check
```

主机工具需要 `gcc`、`clang`、Node.js、Python 3（Pillow、cairosvg）。图集/过渡帧的生成方式见 `tools/readme.md` 与 `art/Mugi/README.md`。

## 经验汇总

从 v1 到 v7.25 再到 1.0 踩过的坑、有效方案和验证方法整理在 [`docs/experience.md`](docs/experience.md)，包括：

- ANE / KRW 载入延迟校准、模型副本清理、host_statistics 计数门、KASLR 内存余量与缓存位置；
- jinsb pump 引导、同轮 retain、TRO 链表手术、看门狗 check-in、陈旧目标防护与 SpringBoard 列表快照；
- 90 秒影片、步态落脚锁、同索具矢量过渡帧、点击气泡；
- SpringBoard 侧内存所有权与 highwater 教训、放/收清理流程；
- UI 与发布流程的收敛经验。

## 许可与致谢

本仓库是 [Revealer-team/Terminus](https://github.com/Revealer-team/Terminus) 的衍生作品，遵循 GPL-3.0（含上游 Dopamine / MIT 例外），详见 `LICENSE.txt`。

- [0xjohnny](https://x.com/0xjohnny)：ANE 内核利用
- [@ecc521](https://x.com/ecc521)：KASLR slide 恢复
- [forcequit](https://x.com/forcequitOS)：RemoteCall
- [34306](https://github.com/34306)：jinsb pump / 跨进程调用通道
- [htrowii](https://x.com/htrowii)、[weezerOSINT](https://x.com/weezerOSINT)：ANE 研究与逆向工具
- [alfiecg24](https://github.com/alfiecg24)：libgrabkernel2
- Akamugi 柴犬矢量原画与特效素材（PR #1）
