# DEVLOG

> 每一步（每课）一条：**时间 + 事实 + 验证 + 心得**。
> 心得用自己的话写，至少三行——写不出来，说明这一步还没真懂。
> 进度总览见 [ROADMAP.md](ROADMAP.md)；教法与路线见 [plans/00-课程总纲.md](plans/00-课程总纲.md)。

---

## 2026-12-17 14:19 · 准备 · 建立课程文档与路线

- **改动**：新建 `ROADMAP.md`、`plans/00-课程总纲.md`、`DEVLOG.md`；确定陪写模式（给参考代码、用户亲手敲）、目标为实现对比（直觉版普通算法 vs 标准 Boids 三规则）、课程 0–6 路线。
- **为什么**：把教学约定与路线落进文件，每一步可追溯。
- **验证**：本机 g++ 15.2 / CMake 4.2.3 / SDL2 2.32.10 可用，`find_package(SDL2)` 包存在。
- **验收**：—
- **心得**：待补（可随时补写，不阻塞课程）。

---

## 2026-12-17 14:38 · 课 0 · 热身跑通

- **改动**：用户敲完 `CMakeLists.txt` 与 `src/main.cpp`；修正 `project(boids LANGUAGE CXX)` → `LANGUAGES CXX`（CMake 把 `LANGUAGE` 当成语言名）。用户确认跑通。
- **验证**：窗口 960×720 深色背景中央一个白点，ESC 关闭。用户验收“好了”。
- **提示**：CMake 三件套 `cmake -S . -B build` / `cmake --build build` / `./build/boids` 已讲；读错误信息定位到 `project()` 行。
- **心得**：待补（可随时补写，不阻塞课程）。

---

## 2026-12-17 15:22 · 课 1 · 单只 boid 跑通

- **改动**：新增 `src/vec2.hpp`（Vec2 运算符/长度/归一化）；`main.cpp` 改为一只 Boid（pos/vel）+ dt 更新 + 三角形朝速度方向 + 边界环绕 + `SDL_RenderGeometry` 绘制。用户把窗口改成 `SDL_WINDOW_RESIZABLE`，反馈边界环绕写死了 960×720；改为每帧 `SDL_GetRendererOutputSize` 读取实际尺寸（0 尺寸保护）。用户确认跑通。
- **验证**：编译运行通过；拖动窗口后鸟在可见边界正确环绕。
- **心得**：待补（可随时补写，不阻塞课程）。

---

## 2026-12-18 10:28 · 课 2 · 用户扩展 leader_follow，排查分离力

- **背景**：用户自行写了 `leader_follow.cpp`（10 leader + 200 follower，follower 受 leader 的 1/r² 加权吸引 + 噪声）与 `leader_follow_with_seperate.cpp`（尝试加分离力），反馈“很卡，而且也没有排斥”。
- **根因**：
  1. `sperate_force` 内 `all_birds` 是拷贝 —— 改的是副本，函数返回即丢弃，原鸟速度不变。
  2. `get_around_birds` 把自己也算进邻居：距离 0 → `0 * (1/0)` = NaN；`Vec2::normalized()` 对 NaN 走 `len > 0.0f` 为假的分支返回 `{0,0}`，分离加速度恒为 0。
  3. `sperate_force` 被放在 follower 循环里，每帧调用 200 次；每次 O(210²) 距离计算 + 每只鸟分配 `around_birds` 向量 → 约 880 万次距离/帧 + 4 万次堆分配/帧。
  4. CMakeLists 里新目标源文件漏了 `.cpp`（CMake 4.2 自动补全仍能编过，已提示写全）。
- **修复方案（参考代码）**：`sperate_force` 每帧只调一次（挪到 main 循环）；用 `std::vector<Boid*>` 指向原鸟不拷贝；内层直接遍历、不建 `around_birds`；跳过自己 + `d2 < 1e-6f` 防除零；新增 `ACCEL_SEPARATE` / `SEPARATE_RADIUS` 常量。
- **验证**：参考代码 g++ 编译 + 无头运行通过；离线模拟 12 s：平均最近邻距离 6.6 → 14.2 px，<12px 重叠对 462 → 73。
- **心得**：待补（可随时补写，不阻塞课程）。

---

## 2026-12-18 11:03 · 课 2 收尾 → 课 3 · 标准 Boids

- **改动**：用户应用分离力修复并确认进入下一步；课 2 记为完成（`center_gather` / `leader_follow` / `leader_follow_with_seperate` 三个实验程序）。进入课 3：新建 `src/boids_standard.cpp`（目标 `boids_standard`）实现 Reynolds 1987 标准 Boids。
- **课 3 内容**：单一鸟群；转向力 `steer = limit(desiredVel - vel, MAX_FORCE)`；三条规则（分离 24px 内 1/r² 加权、对齐邻居平均速度、聚合邻居平均位置）；环面最短位移 `wrapDelta`；参数 `MAX_SPEED 160 / MIN_SPEED 80 / MAX_FORCE 240 / PERCEPTION_RADIUS 70`，权重 1.5 / 1.0 / 1.0。
- **验证**：参考代码 CMake 构建 + 无头运行通过；离线模拟 25 s 两随机种子：极化度 0.92 / 0.91、平均最近邻 16.7 / 15.8 px、全部个体有 ≥3 个邻居（稳定成群的群体飞行）。
- **心得**：待补（可随时补写，不阻塞课程）。

---

## 2026-12-18 18:04 · 课 3 收尾 → 课 4 · 同屏对比程序

- **改动**：用户完成 `boids_standard.cpp` 并把 `boids` 目标源文件改为它（原单鸟 `main.cpp` 被改名存档为 `scachfold.cpp`），确认进入下一步；课 3 记为完成。课 4：新建 `src/compare.cpp`（目标 `compare`，需 `find_package(SDL2_ttf REQUIRED)` + `SDL2_ttf::SDL2_ttf`）。
- **课 4 内容**：同窗左右并排两个独立世界（各 200 鸟、各自半宽环绕）：左普通算法（全局质心 + 随机扰动），右标准 Boids（三规则，复用 `updateBoids`）。`SDL_RenderSetClipRect` 分区裁剪 + `offsetX` 平移；HUD 用 SDL_ttf（文泉驿微米黑 `/usr/share/fonts/truetype/wqy/wqy-microhei.ttc`）显示方向一致度、平均最近邻、FPS；空格暂停、R 重置、ESC 退出；HUD 半透明底板防遮挡。
- **验证**：参考代码 CMake 构建通过；无头渲染 900 帧截图检查：左侧一致度 0.06 / 最近邻 3.7 px（挤成一团），右侧一致度 0.98 / 最近邻 13.8 px（成群巡游）；中文 HUD 正常显示、左右裁剪正确。
- **心得**：待补（可随时补写，不阻塞课程）。

---

## 2026-12-18 18:06 · 课 4 改向 · 交互 + FPS + 不限帧率

- **决定**：用户否掉同屏对比程序（“这个没必要”），改为在 `src/boids_standard.cpp` 上做：加一点用户交互 + 显示帧率 + 不限制帧率。
- **改动（参考代码）**：
  - 交互：鼠标左键按住 = 吸引（朝鼠标转向力，权重 `W_MOUSE = 2.0`），右键按住 = 排斥；空格暂停、R 重置（抽 `initBirds` 复用）。
  - FPS HUD：链接 `SDL2_ttf`（`find_package(SDL2_ttf REQUIRED)` + `SDL2_ttf::SDL2_ttf`），文泉驿微米黑 16px，每 0.5 s 用未夹紧的 `rawDt` 统计一次帧率；半透明底板 + 操作提示。
  - 不限帧率：渲染器标志去掉 `SDL_RENDERER_PRESENTVSYNC`；物理 `dt` 仍夹到 0.05 s。
- **验证**：参考代码 CMake 构建 + 无头运行通过；无头渲染 600 帧截图确认 HUD 文案与底板布局正常。
- **心得**：待补（可随时补写，不阻塞课程）。

---
