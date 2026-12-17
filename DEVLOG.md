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
