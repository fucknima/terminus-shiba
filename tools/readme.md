# Tools

二狗 1.0 保留的宿主工具：

- `akamugi_render.py`：从 `demo/app/MugiVector/MugiVectorData.h` + `tools/akamugi_cells.json` 渲染 16×13 图集 `demo/app/akamugi_film.png`（200 格）与 `tools/akamugi_atlas_report.json`；`--check` 做一致性校验。
- `akamugi_frames.c`：把矢量 clip/frame 采样成绘制列表（被 `akamugi_render.py` 调用）。
- `gen_transition_cells.mjs`：用 `art/Mugi` 的索具生成 `tools/akamugi_transitions/*.svg`（自定义过渡、打盹/睡眠/醒来格子）。
- `akamugi_cells.json`：图集 48 组 / 200 格的布局与编号定义。
- `akamugi_check.c` / `akamugi_dump.c`：物理影片自检与调试输出（CI 跑 `akamugi_check`）。
- `akamugi_gait_check.mjs`：步态落脚锁的 Node 断言脚本。
- `akamugi_ca_check.m`：macOS 上的 Core Animation 回放检查（m15 兜底流程非阻塞执行）。
- `akamugi_bubble.py` + `akamugi_bubble.json`：生成 6 组 × 14 帧点击气泡 PNG（使用 `fonts/ZCOOLKuaiLe-Regular.ttf`）。
- `gen_app_icon.py`：生成 App 图标与 `ErGouBadge` 图标资源。

生成物已提交在仓库中；改美术或影片配方后按上面工具重新生成并运行 `demo/tests/audit_static.py`。
