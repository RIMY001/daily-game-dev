# 蓝图跟练项目：T_BallonTarget (气球目标射击) [教程视频作者主页](https://space.bilibili.com/1780119810/?spm_id_from=333.788.upinfo.detail.click)

**项目性质**：教程跟练，UE 蓝图基础机制练习
**完成日期**：2026-12-02

## 1. 项目核心功能
通过第一人称视角射击（鼠标点击）气球目标，命中后气球爆炸并播放特效，同时触发计分逻辑。主要练习了蓝图的**角色3C控制**、**事件驱动**、**物理碰撞**与**UI 通信**。

## 2. 核心机制拆解 (蓝图思维)
虽然是跟练，但需要提炼出 UE 蓝图的核心设计模式：

*   **碰撞与射线检测**：`BP_Weapon`中使用了 `LineTraceByChannel` 。气球 Actor的碰撞预设体对 Visibility 查询返回 Block。
*   **事件分发 (Event Dispatcher)**：气球被击中后，是如何通知游戏模式（GameMode）或 UI 加分的？（是通过 Cast 强转，还是用了事件分发器解耦？）教程里`BP_Target`使用蓝图接口（Blueprint Interface） 来通知玩家角色进行加分的，而不是直接去找 GameMode 或 UI。
*   **定时器 (Timer)**：气球是如何实现“几秒后自动消失”或“延迟生成”的？使用`Set Life Span`设置生命周期过期则销毁，`Set Timer by Event`设置计时器来执行生成小球的委托。
*   **对象池意识（延伸思考）**：教程里是用  `Destroy Actor` 做气球生成销毁（思考：如果在商业游戏中，频繁生成和销毁会导致性能问题，后续要学对象池）。

## 3. 踩坑与复盘
*   **问题 1**：蓝图节点连线混乱。
    *   **复盘**：学会使用 `Sequence` 节点和注释框（Comment）进行逻辑分组，保持蓝图整洁。
*   **问题 2**：项目做到瞄准射击部分时游戏时间流逝速度很慢，感觉像是set global time dilation调整了时间倍率一样。甚至动画蓝图里的预览也很慢。目前找不到原因。

## 4. 从蓝图到 C++ 的视角转换
*   **蓝图缺点**：蓝图节点越多，维护成本越高，且难以进行版本控制（.uasset 冲突）。
*   **C++ 替代**：如果把这个项目的计分逻辑改用 C++ 写，我会创建一个 `UScoreComponent` 挂载到玩家身上，暴露 `UFUNCTION(BlueprintCallable)` 供蓝图调用。

## 5. 下一步计划
*   可以用C++自己实现这个游戏demo

## 6.项目总结与梳理

### 一：项目全局架构表

这张表解决"我项目里到底有哪些类、各管什么"的问题。

| 蓝图名称 | 基类 | 一句话职责 | 生命周期 |
| :--- | :--- | :--- | :--- |
| BP_MyGameMode | GameModeBase | 游戏大脑，管角色/UI/胜负规则 | 关卡加载时创建，关卡卸载时销毁 |
| BP_Player | Character | 玩家的3C与射击入口 | GameMode 生成，死亡时销毁 |
| BP_Weapon 和 BP_Pistol | Actor | 武器，只负责"开火"这一件事 | 角色 BeginPlay 时挂载到 Socket |
| BP_Target 及各种子类靶子 | Actor | 靶标，被击中就加分+自毁 | 生成器定时 Spawn，被击中销毁 |
| BP_TargetMaker | Actor | 气球工厂，定时生成靶标 | 关卡常驻 |
| WBP_Score 和 WBP_Time | UserWidget | 显示分数和倒计时 | GameMode 创建并 Add to Viewport |
| WBP_GameOver | UserWidget | 结算界面+重开按钮 | 时间归零时才创建 |

**填写要点**：第三列"一句话职责"必须能用一句不含"和"的话说清楚。如果你写不出这句话，说明这个蓝图职责过重，该拆分了。

### 二：通信关系表（核心，解决"类之间怎么连"）

| 发起方 | 动作 | 接收方 | 通信方式 | 为什么这么选 |
| :--- | :--- | :--- | :--- | :--- |
| BP_Pistol | 射线打中物体 | BP_Target | 蓝图接口（可伤害接口） | 武器不该知道"气球"的存在，打中箱子、敌人也该通用 |
| BP_Target | 被击中加分 | WBP_Score | 蓝图接口 | 气球和 UI、GameMode 就完全解耦 |
| BP_MyGameMode | 倒计时归零 | WBP_Time | 事件分发器 | 虽然这里是一对一，但因为需要每秒实时通知，所以用事件分发器比直接引用更优雅|
| WBP_GameOver | 点击重开 | 关卡本身 | Open Level | 无需通信，直接重载 |

**判断规则**（记住这三条）：
- **一对一、确定存在、不会变** → 直接引用
- **一对多、广播通知** → 事件分发器
- **多对一、统一规范** → 蓝图接口

### 三：单蓝图骨架模板（解决"打开蓝图不知道从哪下手"）

打开任何一个蓝图，先别连线，按这个顺序在"我的蓝图"面板里搭骨架：

```
1. 变量（Variables）
   - 状态数据：Score、TimeLeft、bIsAiming
   - 引用数据：WeaponRef、HUDRef
2. 函数（Functions）
   - 对外接口：AddScore()、TakeDamage()、Fire()
   - 内部工具：UpdateUI()、ResetState()
3. 事件分发器（Event Dispatchers）
   - 广播事件：OnScoreChanged、OnGameEnd
4. 事件图表（Event Graph）
   - BeginPlay：初始化（只写一次性的东西）
   - Tick：每帧检测（尽量少放东西）
   - 自定义事件：响应按键、响应定时器
```

**关键习惯**：BeginPlay 里只放"初始化"，Tick 里只放"必须每帧做的事"。新手最大的问题就是把所有逻辑堆进 Tick。

### 四：节点速查卡（解决"API没掌握"）

不背节点，按"我要做什么"去查，查到了记在这里：

| 我想做的事 | 用哪个节点 | 关键参数说明 |
| :--- | :--- | :--- |
| 让角色移动 | Add Movement Input | 输入向量，不是直接改坐标 |
| 检测打中了什么 | Line Trace By Channel | 起点、终点、碰撞通道 |
| 拆解命中结果 | Break Hit Result | 取出"打中了谁"和"打在哪" |
| 生成一个Actor | Spawn Actor From Class | 类、位置、旋转 |
| 定时执行 | Set Timer by Event | 事件、间隔、是否循环 |
| 显示UI | Create Widget + Add to Viewport | 先实例化，再挂到视口 |
| 更新文本 | Set Text | 传入 FText |
| 重载关卡 | Open Level | 传当前关卡名 |

**记录方法**：每查到一个节点，就在表里加一行，写上"我想做的事"。

### 五：复盘检查清单

1. 这个项目的 `main` 在哪里？    `BP_MyGameMode` 的 `Event BeginPlay`
2. 游戏启动后，第一个被创建的是什么？    `BP_MyGameMode` 本身。
3. 玩家按下射击键，到气球消失，中间经过了几个蓝图？  3个蓝图。`BP_Player`接收输入按键 → 调用武器蓝图的 `Fire()`,`BP_Weapon`射线检测命中 → 播放特效音效 → 调用气球接口,`BP_Target`被击中事件触发 → 调用角色接口 玩家得分(10) → 自毁,`BP_Player`（又回来了）	接口被调用 → 加分 → 广播事件
4. 分数存在哪个类里？UI 是怎么知道分数变化的？   分数存在 `BP_Player`（玩家角色）的变量里.角色加完分，手里拿着 HUD 的引用直接调用它的函数；HUD 手里拿着 Score Widget 的引用再往下调用。UI 不是"主动监听到"的，是被别人一层一层通知的。
5. 倒计时归零后，是谁在控制"停止游戏"？  `BP_MyGameMode`它在"倒计时"自定义事件里判断 剩余时间 <= 0 时：清除定时器（停止计时）;禁用玩家输入（Set Input Mode / Disable Input）;创建 `WBP_GameOver` 结算界面
6. 如果要加一种新靶子，需要改哪几个蓝图？  加一个BP_Balloon，继承`BP_Target`

---

