# CS100 HW7：愤怒的小鸟起步包

在解压后的根目录运行：

```sh
make -j
make run
```

Linux/WSLg 需要 C/C++ 编译器、GNU Make、OpenGL 和 X11 开发库。Ubuntu 可安装 `build-essential libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev`。macOS 安装 Xcode Command Line Tools（`xcode-select --install`）。raylib 5.5、Box2D 3.1.1 都随包提供，不通过 Homebrew 或网络下载。

现在程序只预览 1-1 的原版布局。方向键看场地，滚轮缩放，F1 在弹弓和猪堡间切换，F2–F4 显示按键提示，Esc 退出。`./build/AngryBirds --level 1-10` 可预览蓝鸟关。预览刚体是静态的，不会自动坍塌，也没有发射或胜负逻辑。

1. 先读[起步指南与题面入口](HW7guidance.md)，然后阅读 `include/Framework` 提供的接口。
2. 在 `GameWorld` 与 `GameObject` 目录下实现玩法；`PreviewObject` 只是初次运行的静态视图，可用你的鸟、猪和物块类替换。
3. `Physics` 已提供固定步进、位置/速度、冲量和范围查询。你决定什么时候发射、受多少伤、怎样获得分数和怎样结算。建议保留库或框架。
4. 样例让世界长期持有对象，用 `weak_ptr` 记住目标，刻末统一清理。这只是建议，也可以采用其他设计。

## 从预览到自己的对象

- **鼠标**：`GetMousePosition()` 已扣除窗口黑边并换算到 1024 × 600 的逻辑画布，适合判断界面点击。黑边上的点可能在画布外。平移、缩放并 `ClampCamera()` 后，用 `GetMouseWorldPosition()` 和对象的 `Position()` 比较。`ScreenToWorld()` 和 `WorldToScreen()` 在逻辑画布与世界像素之间转换，不要再按窗口大小缩放。
- **刚体**：`PreviewObject` 把 `dynamic` 强制设为 `false`。替换预览时，复制 `type.body` 并填入位置和角度（度），保留原有的动静属性。要让动态物体暂时不参与模拟，创建时设 `enabled = false`，之后调用 `EnablePhysics()`；它不会把静态刚体变成动态刚体。位置和查询半径用世界像素，速度用米/秒，20 世界像素为 1 米。
- **查询**：对象可以通过 `m_world.Level()` 读取当前关卡。`PhysicsWorld().QueryCircle()` 只返回范围内已启用的动态刚体 ID，下一次查询会复用结果容器。用 `FindBody(id).lock()` 临时取得对象，先判空，再检查 `IsDead()`。不要跨关保存 ID、关卡数据的引用或对象强引用。
- **结算和重开**：`GameManager` 不处理 `Update()` 返回的 `LevelStatus`，即使返回 `VICTORY` 或 `DEFEAT` 也会继续调用 `Update()`。由 `GameWorld` 保存状态，决定何时停止模拟、显示结果或重开。要重开本关，可在 `GameWorld::Update()` 开头调用 `Open(m_level.id)` 并结束本刻；不要在碰撞或对象更新回调中直接重开。`Open` 会先释放旧对象再重建物理世界。自己添加的每局状态也要重置。

原版素材仅供课程学习，可交到作业私有仓库，不可公开发布。见 [素材说明](assets/CREDITS.md)。
