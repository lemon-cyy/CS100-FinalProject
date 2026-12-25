# CS100 HW7：愤怒的小鸟起步指南

起步包原样即可编译运行，无需先写链接规则：在解压后有 `Makefile` 的目录运行 `make -j`，编译成功后运行 `make run`。

`framework.mk` 已提供框架、入口、第三方库以及跨平台和编译参数。顶层 `Makefile` 只写了最初示例的编译与链接规则，只改已有 `.cpp` 时直接 `make` 就能生效。第一次新增玩法 `.cpp`（文件名和目录自定），或改名、删除玩法 `.cpp` 时，需自行写编译规则并把新生成的 `.o` 加入最终链接；例如把弹弓上的首只鸟拆成新 `.cpp` 的子类（保留 `type.body.dynamic`），重新编译运行并看到它在重力下下落，即说明已接通。

先用方向键移动视角、滚轮缩放，查看 1-1 的静态布局。框架提供关卡读取、绘制和 Box2D 物理接口。可以从 `GameWorld` 中创建 `PreviewObject` 的地方开始读，发射和胜负逻辑由你实现。

[打开本题课程指南](https://vsplab.cn/courses/cs100/hw7/#guide-angrybirds)。完整要求和评分以课程网页为准。

## 物理封装与高频避坑

- **小鸟刚体开关与 `BodySpec` 断言**：`m_campaign.BirdType(...).body` 默认不会开启 `bullet` 和 `bird`，构造小鸟刚体时务必手动补 `spec.bullet = true`（防高速穿墙）和 `spec.bird = true`（关闭鸟-鸟碰撞，防蓝鸟分裂瞬间互撞）；待发态设 `enabled = false`（不要把 `dynamic` 改成 `false`，否则后续 `EnablePhysics()` 无法变回动态刚体）。起步包未定义 `NDEBUG`，自定义 `BodySpec`（包括无碰撞辅助对象）即使 `enabled = false`，`size` 也必须为正数，传默认 `{0, 0}` 或在 `m_physics.Reset()` 前建 `GameObject` 会直接触发 `B2_ASSERT` 崩溃。
- **单位与角度**：世界坐标以像素计（`y` 向下，`PIXELS_PER_METRE = 20` 像素 = 1 物理单位），`BodySpec.size` 填完整宽高（圆形 `size.x` 是直径）；轨迹预测、位置和 `Physics::QueryCircle(center, radius)` 均按**世界像素**计（物理半径/速度/重力叠加到像素坐标前须乘 `20`）；`SetVelocity(v)` 收速度（物理单位/秒），`ApplyImpulse()` 收冲量（`Mass() × v`）；角度字段均为**度**，唯独 `Physics::UnitVector(radians)` 收**弧度**，且 `MoveTo(pos)` 会将角度重置为 `0`。
- **地面、开局静置与伤害字段**：`Physics::Reset()` 不自带地面，`m_level.objects` 中混有 `BlockMaterial::GROUND`（地面与不可破坏地台）和 `DECORATION`，须创建刚体但豁免受伤并跳过空贴图绘制。原版关卡积木有微小落差，建议开局静默步进少量 `m_physics.Step()`（不分发 `OnImpact`）或首鸟发射前免伤。`damagedThresholds` 降序且末项为负；`damageFactors` 存在**攻击者（小鸟）**身上而非方块上；`Damage()` 入口先判 `if (IsDead()) return;` 防同 tick 多接触点重复计分。
- **前景绘制与输入封装**：`DrawForeground()` 调用前框架已执行 `EndMode2D()`，默认处于屏幕坐标；在其中画前叉、前皮筋、轨迹预测点或世界粒子须手动包 `BeginMode2D(m_camera)` / `EndMode2D()`。切忌直接调 raylib 原生输入，统一用框架的 `GetKey*()` / `GetMousePosition()` / `GetMouseWorldPosition()`（滚轮与位移在 `GameManager::Instance()` 上）。
- **出界、爆炸与析构顺序**：`m_level.bounds.y` 顶边仅到 `ground - 720`，高抛满拉必超顶边，判小鸟出界**只判左、右、下三边加超时，绝不判上边界**；猪/方块滚落地面下方必须判死。`Physics::QueryCircle()` 仅返回启用动态体且复用内部容器，爆炸建议延迟到下一 tick `Step()` 前结算并防零距离除零。`CleanUp()` 须先清空所有 `shared_ptr<GameObject>` 再调 `m_physics.Clear()`；重开调 `Open(m_level.id)` 须先读完关卡再 `CleanUp()` 防 `string_view` 悬空。`1-01` 原版三星线 `32,000` 需配伤害小分（参考 `10 × damage`），否则按自家计分规则集中配置星级线。

## 两人用 Git 协作

1. 一人建 GitHub 私有仓库并邀请队友。把起步包内容直接放在仓库根目录。首次 `git add` 前，**自行创建并提交根目录的 `.gitignore`**，每行一条：

   ```text
   build/
   .vscode/
   ```

2. 两人用各自的账号、姓名和邮箱提交并推送自己的改动。合并后用 `git log --oneline --graph` 确认最终分支保留了双方的提交。
3. 一人在 Gradescope 选择 GitHub 仓库和最终分支提交，再到 Group Members 添加队友。每次提交后，两人都要确认同一份提交下有双方的名字。
