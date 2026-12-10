# UE5 C++多人游戏学习笔记（02.2 ~ 02.11）

## 02.2 编辑器内测试多人游戏（Testing Multiplayer In-Editor）

### 核心作用

无需打包项目、无需多台设备，直接在UE编辑器内模拟多客户端/服务器环境，快速验证多人逻辑的正确性，是多人开发最基础的调试手段。

### 三种网络运行模式

在编辑器Play按钮的下拉选项中，可选择三种网络模式，对应不同的测试场景：

1. **单机运行（Play Standalone）**
不启动网络环境，仅运行单个游戏实例，和普通单机游戏一致，用于测试非联网逻辑。
2. **监听服务器模式（Play as Listen Server）**
当前编辑器窗口同时承担「服务器+客户端」的功能，额外打开的窗口作为客户端连接进来。适合快速测试P2P架构、房主建房的逻辑。
3. **客户端模式（Play as Client）**
后台自动启动一个无画面的专用服务器（Dedicated Server），编辑器窗口仅作为客户端连接到该服务器。适合测试纯客户端逻辑、专用服务器架构的bug。

### 基础配置方法

- 在Play下拉菜单的**Number of Players**中设置玩家总数，比如设为2，就会同时启动2个游戏实例。
- 可通过**Advanced Settings**配置窗口大小、是否单进程运行等参数，多进程模式更接近真实打包后的运行环境。
- 测试时可通过`HasAuthority()`、`Role`等接口区分服务器端与客户端，验证网络复制逻辑。

## 02.3 局域网连接（LAN Connection）

### 核心概念

LAN（局域网）连接是指在同一本地网络下，多台设备通过IP地址直接建立网络连接，不依赖第三方在线平台（如Steam），是多人游戏最基础的联网形式。

### 技术特点

- 无需账号体系、无需平台SDK，仅依赖IP+端口即可建立连接。
- 延迟低、稳定性高，适合本地同屏、局域网对战类游戏。
- UE中LAN连接底层基于`IpNetDriver`，使用UDP/TCP协议传输数据。

### C++实现的核心逻辑

1. **服务器端**：调用`Listen()`开启端口监听，等待客户端连接。
2. **客户端**：调用`ClientTravel()`，传入服务器的局域网IP地址，发起连接请求。
3. 与后续在线会话的区别：LAN连接仅解决「连通性」问题，不具备会话搜索、玩家管理、平台匹配等高级功能。

## 02.4 在线子系统（Online Subsystem, OSS）

### 设计理念：平台抽象层

在线子系统是UE提供的一套**跨平台在线功能抽象层**，它把Steam、EOS、Xbox Live、PSN等不同平台的在线服务，封装成统一的接口。开发者只需要写一套代码，切换平台时仅修改配置即可，无需重写业务逻辑。

### 核心特性

1. **异步化设计**：所有网络操作都是异步执行的，通过**委托（Delegate）** 回调通知结果，避免阻塞游戏主线程。
2. **模块化接口**：按功能拆分为会话接口、身份接口、成就接口、好友接口等，每个接口独立实现。
3. **多服务兼容**：同一套代码可适配多个在线平台，不与单一平台SDK强绑定。

### 核心接口分类

- **Session Interface（会话接口）**：管理游戏房间的创建、搜索、加入、销毁，是多人游戏最核心的接口。
- **Identity Interface（身份接口）**：处理玩家登录、账号验证、唯一ID获取。
- **Friends Interface（好友接口）**：读取好友列表、发送邀请。
- **Achievements Interface（成就接口）**：解锁、查询平台成就。

## 02.5 在线会话与会话接口

### 什么是在线会话

会话（Session）可以理解为「游戏房间」：一个会话对应一场正在运行的游戏，包含最大玩家数、地图名称、游戏模式等属性，玩家通过搜索并加入会话来进入游戏。

### 会话的完整生命周期

1. 创建会话 → 2. 等待玩家加入 → 3. 注册玩家 → 4. 开始游戏 → 5. 结束/销毁会话

### 会话接口的核心能力

`IOnlineSession`是所有会话操作的入口，提供了完整的会话生命周期管理能力：

- 创建/销毁会话
- 搜索/过滤会话
- 加入/退出会话
- 更新会话设置

### 委托机制基础

所有会话操作都是**异步操作**——发起请求后不会立刻返回结果，而是等平台后台处理完成后，通过「委托」通知程序。

- **委托（Delegate）**：可以理解为「事件的登记处」，提前告诉系统「这件事做完之后，要调用哪个函数」。
- **回调（Callback）**：事件完成后被委托调用的函数，用于处理成功/失败的结果。
- **绑定（Bind）**：把回调函数和委托关联起来的操作，建立「事件→响应函数」的映射。

## 02.6 配置Steam在线服务

要使用Steam平台的在线功能，需要在项目中引入Steam OSS模块并完成配置。

### 1. 模块依赖配置（Build.cs）

在项目的`.Build.cs`文件中，添加在线子系统和Steam模块的依赖：

```
PublicDependencyModuleNames.AddRange(new string[]
{
    "OnlineSubsystem",
    "OnlineSubsystemSteam"
});
```

### 2. 引擎配置（DefaultEngine.ini）

在`Config/DefaultEngine.ini`中添加网络驱动和平台服务配置：

```
; 配置网络驱动，优先使用Steam网络驱动，失败则回退到IP驱动
[/Script/Engine.GameEngine]
+NetDriverDefinitions=(DefName="GameNetDriver",DriverClassName="OnlineSubsystemSteam.SteamNetDriver",DriverClassNameFallback="OnlineSubsystemUtils.IpNetDriver")

; 指定默认在线服务为Steam
[OnlineSubsystem]
DefaultPlatformService=Steam
```

### 3. Steam AppID配置

在项目目录下创建`steam_appid.txt`，填入你的游戏Steam AppID；开发测试阶段可使用测试用AppID（如480，SpaceWar的测试ID）。运行游戏时需保持Steam客户端处于登录状态。

## 02.7 从C++访问在线子系统

完成配置后，就可以在C++代码中获取在线子系统实例，进而操作会话接口。

### 核心代码步骤

1. 获取在线子系统

```
// 获取全局在线子系统实例
IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
if (OnlineSubsystem == nullptr)
{
    // 子系统获取失败，通常是平台服务未启动
    return;
}
```

2. 获取会话接口

```
// 从子系统中获取会话接口，所有会话操作都通过它完成
IOnlineSessionPtr SessionInterface = OnlineSubsystem->GetSessionInterface();
if (!SessionInterface.IsValid())
{
    return;
}
```

> 
> 说明：`IOnlineSessionPtr`是智能指针，自动管理生命周期；后续所有创建、查找、加入会话的操作，都通过这个接口指针调用。

## 02.8 创建会话（Creating a Session）【重点详解】

### 先搞懂：委托、回调、绑定的完整逻辑

创建会话是一个典型的异步操作：你调用`CreateSession`只是向Steam平台发送了「创建房间」的请求，平台需要时间处理，处理完成后才会通知你结果。

我们用「寄快递」类比：

- 调用`CreateSession` = 你把快递交给快递员（发起请求）
- 委托 = 快递单上的「收件人电话」（提前留好联系方式）
- 绑定 = 你把自己的手机号填到快递单上（把回调函数和委托关联）
- 回调 = 快递送达后快递员给你打电话（操作完成后执行你的函数）
- 回调函数的参数 = 快递员告诉你「送达成功/丢件失败」

### 创建会话完整5步流程

#### 步骤1：定义委托句柄与回调函数

在类的头文件中，声明委托句柄（用于后续解绑）和回调函数：

```
// 委托句柄，用于管理委托的生命周期
FDelegateHandle CreateSessionCompleteHandle;

// 回调函数：会话创建完成后自动调用
void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
```

#### 步骤2：创建委托对象并绑定回调

在执行创建前，先把回调函数和委托绑定：

```
// 创建委托对象，绑定当前类的回调函数
FOnCreateSessionCompleteDelegate CreateDelegate;
CreateDelegate.BindUObject(this, &UYourClass::OnCreateSessionComplete);

// 把绑定好的委托，添加到会话接口的委托列表中
// 相当于告诉会话接口：创建完成后，记得调用我这个委托
CreateSessionCompleteHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(CreateDelegate);
```

#### 步骤3：配置会话设置

创建`FOnlineSessionSettings`对象，设置房间的各项属性：

```
TSharedRef<FOnlineSessionSettings> SessionSettings = MakeShared<FOnlineSessionSettings>();

// 最大玩家数
SessionSettings->NumPublicConnections = 4;
// 是否公开可搜索（设为true才能被其他玩家搜到）
SessionSettings->bShouldAdvertise = true;
// 是否是局域网匹配（false则走Steam在线）
SessionSettings->bIsLANMatch = false;
// 是否允许游戏进行中加入
SessionSettings->bAllowJoinInProgress = true;
// 是否启用在线状态
SessionSettings->bUsesPresence = true;

// 自定义会话属性，比如地图名、游戏模式
SessionSettings->Set(SETTING_MAPNAME, FString("MainMap"), EOnlineDataAdvertisementType::ViaOnlineService);
```

#### 步骤4：发起创建会话请求

调用接口正式发起创建请求：

```
// 0代表本地玩家索引（通常第一个玩家就是0）
// NAME_GameSession是UE默认的会话名称
bool bStarted = SessionInterface->CreateSession(0, NAME_GameSession, SessionSettings);
if (!bStarted)
{
    // 请求发起失败，直接清理委托
    SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
}
```

#### 步骤5：在回调函数中处理结果

会话创建完成（成功/失败）后，引擎会自动调用我们绑定的回调函数：

```
void UYourClass::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
    // 1. 先清理委托，避免重复触发
    if (SessionInterface.IsValid())
    {
        SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
    }

    // 2. 处理结果
    if (bWasSuccessful)
    {
        // 创建成功：服务器切换到游戏地图，等待玩家加入
        GetWorld()->ServerTravel("MainMap?listen");
    }
    else
    {
        // 创建失败：打印日志、提示玩家
        UE_LOG(LogTemp, Warning, TEXT("创建会话失败"));
    }
}
```

### 关键注意点

- 委托用完必须解绑/清理，否则可能导致悬垂指针、重复回调。
- `CreateSession`的返回值只代表「请求是否成功发起」，不代表创建结果，真正的结果只在回调里。
- 会话创建成功后，服务器必须调用`ServerTravel`并加上`?listen`参数，才能开始监听客户端连接。

## 02.9 设置加入游戏会话（Setup for Joining Game Sessions）【重点详解】

加入会话分为两步：先**搜索会话**（找到房间），再**加入会话**（进入房间）。本节课核心是实现「搜索会话」的逻辑，同样基于委托异步机制。

### 核心搜索对象：FOnlineSessionSearch

这是搜索会话的容器，既包含搜索条件，也会存储搜索到的所有结果。

- `bIsLanQuery`：是否搜索局域网房间
- `MaxSearchResults`：最大搜索结果数量
- `QuerySettings`：搜索过滤条件（比如只搜指定游戏模式的房间）
- `SearchResults`：搜索完成后，所有符合条件的会话结果存在这里

### 查找会话完整流程

#### 步骤1：声明成员变量

头文件中声明搜索对象、委托句柄和回调函数：

```
// 搜索对象，必须存为成员变量，否则函数结束就被销毁了
TSharedPtr<FOnlineSessionSearch> SessionSearch;

// 查找完成的委托句柄
FDelegateHandle FindSessionsCompleteHandle;

// 查找完成的回调函数
void OnFindSessionsComplete(bool bWasSuccessful);
```

#### 步骤2：绑定委托

和创建会话逻辑一致，先把回调和委托绑定，注册到会话接口：

```
// 创建委托并绑定回调
FOnFindSessionsCompleteDelegate FindDelegate;
FindDelegate.BindUObject(this, &UYourClass::OnFindSessionsComplete);

// 注册到会话接口
FindSessionsCompleteHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(FindDelegate);
```

#### 步骤3：配置搜索参数，发起搜索

```
// 初始化搜索对象
SessionSearch = MakeShared<FOnlineSessionSearch>();
// 设为false表示搜索Steam在线房间，true则搜索局域网
SessionSearch->bIsLanQuery = false;
// 最多返回10个结果
SessionSearch->MaxSearchResults = 10;

// 可选：添加过滤条件，比如只搜索启用了presence的房间
SessionSearch->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);

// 发起搜索请求，0代表本地玩家索引
bool bStarted = SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
if (!bStarted)
{
    // 发起失败，清理委托
    SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
}
```

#### 步骤4：回调中处理搜索结果

搜索完成后，回调函数自动执行，我们可以遍历结果、展示给玩家：

```
void UYourClass::OnFindSessionsComplete(bool bWasSuccessful)
{
    // 清理委托
    if (SessionInterface.IsValid())
    {
        SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
    }

    if (bWasSuccessful && SessionSearch.IsValid())
    {
        // 遍历所有搜索结果
        for (const FOnlineSessionSearchResult& Result : SessionSearch->SearchResults)
        {
            // 获取房间信息：玩家数、最大人数、自定义属性等
            int32 CurrentPlayers = Result.Session.NumOpenPublicConnections;
            int32 MaxPlayers = Result.Session.SessionSettings.NumPublicConnections;
            
            // 可以把结果存入UI列表，供玩家选择加入
            UE_LOG(LogTemp, Log, TEXT("找到房间，当前玩家：%d/%d"), CurrentPlayers, MaxPlayers);
        }
    }
}
```

### 关键注意点

- `FOnlineSessionSearch`必须作为类成员变量保存，不能是局部变量——因为搜索是异步的，函数执行完后局部变量会被销毁，回调时就访问不到结果了。
- 搜索结果中`FOnlineSessionSearchResult`包含了会话的完整信息，后续加入会话时需要把这个对象传进去。

## 02.10 Steam Regions

### 核心概念

Steam Regions即Steam的区域服务器节点，Steam会根据玩家的地理位置，将玩家匹配到就近的服务器节点。

### 对多人游戏的作用

1. **降低延迟**：玩家连接就近的Steam数据中心，减少网络传输距离，降低ping值。
2. **优化匹配质量**：同区域玩家网络环境更接近，游戏体验更稳定。
3. 开发中无需手动指定区域，Steam SDK会自动根据玩家IP选择最优节点；会话搜索时也会优先返回同区域的房间。

# UE5 C++多人游戏学习笔记（02.12 ~ 02.25）

## 整体架构总览：三层委托传递体系

本阶段的核心设计是**「分层解耦+委托向上传递」**，将多人会话逻辑拆分为三个层级，每一层只和相邻层交互，通过委托完成异步事件的通知，彻底隔离UI与底层平台SDK。

| 层级 | 所属类 | 核心职责 | 委托角色 |
| --- | --- | --- | --- |
| 底层平台层 | `IOnlineSession`（OSS原生接口） | 直接和Steam/EOS等平台交互，执行创建/查找/加入会话的异步操作 | 提供原生委托，异步操作完成后触发 |
| 业务封装层 | `UMultiplayerSessionsSubsystem`（自定义游戏实例子系统） | 封装OSS底层逻辑，统一管理会话生命周期，对外提供简洁接口 | 1. 向内：绑定OSS原生委托，接收底层结果   2. 向外：定义自定义委托，向UI层广播结果 |
| UI表现层 | `UMenuWidget`（菜单控件类） | 处理按钮交互、UI状态更新、关卡跳转 | 绑定子系统的自定义委托，接收业务结果并更新UI |

---

## 02.12 创建插件（Creating a Plugin）

### 插件的作用

将多人会话功能封装为独立插件，实现**模块化复用**：可以直接挂载到任意UE项目中，无需重复编写代码，和游戏主逻辑完全解耦。

### 插件核心配置

1. **模块依赖配置（插件.Build.cs）**
必须添加在线子系统相关依赖，插件才能访问OSS接口：
```
PublicDependencyModuleNames.AddRange(new string[]
{
    "Core",
    "CoreUObject",
    "Engine",
    "OnlineSubsystem",
    "OnlineSubsystemSteam",
    "UMG"
});
```
2. **插件描述文件（.uplugin）**
声明模块类型为Runtime，指定加载阶段，确保游戏启动时自动加载插件模块。

### 关键设计原则

插件只负责**多人会话的通用逻辑**，不包含任何游戏特定的业务代码；游戏项目通过调用插件提供的子系统接口来使用多人功能。

---

## 02.13 自定义子系统（Creating our Own Subsystem）

### 为什么选择UGameInstanceSubsystem

自定义子系统继承自`UGameInstanceSubsystem`，而非直接写在GameInstance里，原因如下：

1. **生命周期匹配**：和GameInstance生命周期完全一致，游戏全程存在，跨关卡不销毁，适合管理全局的会话状态。
2. **模块化**：一个GameInstance可以挂载多个子系统，每个子系统负责单一功能（会话、存档、用户等），代码更清晰。
3. **自动初始化**：引擎自动创建和销毁，无需手动管理实例，通过`GetSubsystem<>()`即可获取。

### 子系统核心成员

```
class UMultiplayerSessionsSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    // 子系统初始化，引擎自动调用
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    // 子系统销毁，引擎自动调用
    virtual void Deinitialize() override;

private:
    // 缓存会话接口指针，全局唯一，避免重复获取
    IOnlineSessionPtr SessionInterface;
};
```

### 初始化逻辑

在`Initialize`函数中完成OSS接口的获取，这是子系统所有操作的基础：

```
void UMultiplayerSessionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    
    // 获取全局在线子系统
    IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
    if (OnlineSubsystem)
    {
        // 获取会话接口并缓存，后续所有会话操作都用这个指针
        SessionInterface = OnlineSubsystem->GetSessionInterface();
    }
}
```

> 
> 核心意义：把OSS接口的获取、缓存都封装在子系统内部，上层UI完全感知不到底层平台的存在。

---

## 02.14 会话接口委托（Session Interface Delegates）

### 核心概念回顾

OSS的所有会话操作都是**异步非阻塞**的：调用函数只是向平台发送请求，结果通过委托回调返回。`IOnlineSession`接口预定义了一系列原生委托，对应不同的操作结果。

### 常用原生委托类型

| 原生委托名 | 触发时机 | 回调参数 |
| --- | --- | --- |
| `FOnCreateSessionComplete` | 会话创建完成 | 会话名、是否成功 |
| `FOnFindSessionsComplete` | 会话搜索完成 | 是否成功 |
| `FOnJoinSessionComplete` | 会话加入完成 | 会话名、加入结果枚举 |
| `FOnDestroySessionComplete` | 会话销毁完成 | 会话名、是否成功 |

### 子系统内部的委托绑定

子系统在初始化时，就把自己的内部回调函数，和OSS的原生委托绑定在一起。**绑定操作只做一次**，伴随子系统整个生命周期。

#### 1. 头文件声明：内部回调函数 + 委托句柄

```
private:
    /** 内部回调：会话创建完成 */
    void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
    /** 委托句柄：用于解绑，必须保存 */
    FDelegateHandle CreateSessionCompleteHandle;
```

#### 2. 初始化时完成绑定

```
void UMultiplayerSessionsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    // ... 省略获取SessionInterface代码
    
    if (SessionInterface.IsValid())
    {
        // 绑定委托：当OSS创建会话完成时，调用我们的OnCreateSessionComplete
        CreateSessionCompleteHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
            FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnCreateSessionComplete)
        );
    }
}
```

#### 3. 子系统销毁时解绑

```
void UMultiplayerSessionsSubsystem::Deinitialize()
{
    if (SessionInterface.IsValid())
    {
        // 用句柄精准解绑，避免内存泄漏和悬垂回调
        SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
    }
    
    Super::Deinitialize();
}
```

### 关键注意点

- **必须用DelegateHandle管理绑定**：如果不用句柄，无法精准解绑，重复调用会导致一个事件触发多次回调。
- **解绑时机必须对应绑定时机**：子系统初始化时绑定，销毁时解绑，生命周期严格匹配。

---

## 02.15 ~ 02.16 菜单类与子系统访问

### 菜单类的基础结构

菜单类继承自`UUserWidget`，是主菜单UI的逻辑载体，负责按钮交互、状态展示、关卡跳转。

```
class UMenuWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    // Widget创建完成、加入视口时调用
    virtual void NativeConstruct() override;
    // Widget销毁、移除视口时调用
    virtual void NativeDestruct() override;

private:
    // 缓存多人会话子系统指针
    UMultiplayerSessionsSubsystem* MultiplayerSessionsSubsystem;
    
    // 按钮绑定
    UButton* HostButton;
    UButton* JoinButton;
    UButton* QuitButton;
};
```

### 获取自定义子系统

在`NativeConstruct`中获取子系统，这是UI层和业务层建立连接的入口：

```
void UMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();
    
    // 从GameInstance中获取我们的自定义子系统
    if (UGameInstance* GameInstance = GetGameInstance())
    {
        MultiplayerSessionsSubsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
    }
    
    // 绑定按钮点击事件
    if (HostButton)
    {
        HostButton->OnClicked.AddDynamic(this, &ThisClass::OnHostButtonClicked);
    }
}
```

### 按钮回调的职责

UI层的按钮点击回调**只做一件事**：调用子系统的对应接口，不写任何底层会话逻辑。

```
void UMenuWidget::OnHostButtonClicked()
{
    if (MultiplayerSessionsSubsystem)
    {
        // 禁用按钮，防止重复点击
        HostButton->SetIsEnabled(false);
        JoinButton->SetIsEnabled(false);
        
        // 调用子系统的创建会话接口
        MultiplayerSessionsSubsystem->CreateSession(4, FString("FreeForAll"));
    }
}
```

> 
> 设计思想：UI层只负责「发指令」和「收结果」，中间的业务逻辑全部交给子系统，职责单一。

---

## 02.18 ~ 02.19 创建会话：完整委托链路

这是最核心的流程，完整走通「UI按钮 → 子系统 → OSS底层 → 子系统回调 → UI回调」的两层委托传递。

### 第一步：子系统定义对外委托

子系统不能把OSS的原生委托直接暴露给UI，而是定义自己的**动态多播委托**，供UI层绑定。

#### 子系统头文件：声明对外委托

```
// 动态多播委托：创建会话完成，参数为是否成功
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCreateSessionCompleted, bool, bWasSuccessful);

class UMultiplayerSessionsSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    // 对外广播的委托，UI层绑定这个
    FOnCreateSessionCompleted OnCreateSessionCompleted;
    
    // 对外提供的创建会话接口
    void CreateSession(int32 NumPlayers, FString MatchType);
};
```

### 第二步：子系统实现CreateSession接口

```
void UMultiplayerSessionsSubsystem::CreateSession(int32 NumPlayers, FString MatchType)
{
    if (!SessionInterface.IsValid()) return;

    // 1. 配置会话设置
    TSharedRef<FOnlineSessionSettings> SessionSettings = MakeShared<FOnlineSessionSettings>();
    SessionSettings->NumPublicConnections = NumPlayers;
    SessionSettings->bShouldAdvertise = true;
    SessionSettings->bUsesPresence = true;
    SessionSettings->bAllowJoinInProgress = true;
    SessionSettings->bIsLANMatch = false;
    
    // 设置自定义游戏模式属性
    SessionSettings->Set(FName("MatchType"), MatchType, EOnlineDataAdvertisementType::ViaOnlineService);

    // 2. 调用OSS原生接口，发起创建请求
    SessionInterface->CreateSession(0, NAME_GameSession, SessionSettings);
}
```

### 第三步：子系统内部回调（第一层委托回调）

OSS创建完成后，触发子系统的内部回调函数。这里做三件事：处理结果、清理状态、广播对外委托。

```
void UMultiplayerSessionsSubsystem::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
    if (bWasSuccessful)
    {
        // 创建成功：服务器跳转到大厅关卡
        if (UWorld* World = GetWorld())
        {
            World->ServerTravel(LobbyPath + "?listen");
        }
    }
    
    // 广播对外委托，通知所有绑定的UI
    OnCreateSessionCompleted.Broadcast(bWasSuccessful);
}
```

### 第四步：菜单类绑定子系统委托（第二层委托绑定）

UI层在Widget激活时，绑定子系统的对外委托；失活时解绑。

#### 头文件声明UI层回调

```
protected:
    // 创建会话完成的UI回调
    UFUNCTION()
    void OnCreateSessionCompleted(bool bWasSuccessful);
```

#### 绑定时机：NativeConstruct

```
void UMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();
    // ... 省略获取子系统代码
    
    if (MultiplayerSessionsSubsystem)
    {
        // 绑定子系统的对外委托
        MultiplayerSessionsSubsystem->OnCreateSessionCompleted.AddDynamic(this, &ThisClass::OnCreateSessionCompleted);
    }
}
```

#### 解绑时机：NativeDestruct

```
void UMenuWidget::NativeDestruct()
{
    if (MultiplayerSessionsSubsystem)
    {
        // 移除委托绑定，防止Widget销毁后回调触发崩溃
        MultiplayerSessionsSubsystem->OnCreateSessionCompleted.RemoveDynamic(this, &ThisClass::OnCreateSessionCompleted);
    }
    
    Super::NativeDestruct();
}
```

### 第五步：UI层回调处理

```
void UMenuWidget::OnCreateSessionCompleted(bool bWasSuccessful)
{
    if (bWasSuccessful)
    {
        // 创建成功：可以播放加载动画、隐藏菜单
        RemoveFromParent();
    }
    else
    {
        // 创建失败：恢复按钮可用，提示玩家
        HostButton->SetIsEnabled(true);
        JoinButton->SetIsEnabled(true);
        // 可添加错误提示文本
    }
}
```

### 完整调用时序图

```
玩家点击Host按钮
    ↓
MenuWidget::OnHostButtonClicked()
    ↓ 调用子系统接口
MultiplayerSessionsSubsystem::CreateSession()
    ↓ 调用OSS原生接口
IOnlineSession::CreateSession()
    ↓ 平台异步处理（Steam后台创建房间）
    ↓ 处理完成，触发原生委托
MultiplayerSessionsSubsystem::OnCreateSessionComplete()  ← 第一层回调
    ↓ 广播自定义委托
MenuWidget::OnCreateSessionCompleted()  ← 第二层回调
    ↓ 更新UI/跳转关卡
```

---

## 02.20 ~ 02.22 查找与加入会话：委托扩展

查找和加入会话的委托传递逻辑，和创建会话完全一致，只是对应不同的原生委托和自定义委托。

### 查找会话的委托链路

1. **OSS原生委托**：`FOnFindSessionsComplete`
2. **子系统内部回调**：`OnFindSessionsComplete`，处理搜索结果
3. **子系统对外委托**：`FOnFindSessionsCompleted`，参数为搜索结果数组+是否成功
4. **UI层回调**：接收结果，更新房间列表UI

### 加入会话的委托链路

1. **OSS原生委托**：`FOnJoinSessionComplete`
2. **子系统内部回调**：`OnJoinSessionComplete`，获取连接字符串，执行ClientTravel
3. **子系统对外委托**：`FOnJoinSessionCompleted`，参数为加入结果枚举
4. **UI层回调**：处理成功/失败状态

### 加入会话的核心内部逻辑

子系统内部加入完成回调中，必须通过`GetResolvedConnectString`获取平台专用连接地址，再让客户端跳转：

```
void UMultiplayerSessionsSubsystem::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
    if (Result == EOnJoinSessionCompleteResult::Success)
    {
        FString ConnectString;
        // 获取平台解析后的连接字符串（Steam下不是普通IP）
        if (SessionInterface->GetResolvedConnectString(NAME_GameSession, ConnectString))
        {
            if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
            {
                // 客户端旅行到服务器
                PlayerController->ClientTravel(ConnectString, TRAVEL_Absolute);
            }
        }
    }
    
    // 广播对外委托
    OnJoinSessionCompleted.Broadcast(Result);
}
```

---

## 02.23 追踪进入玩家（Tracking Incoming Players）

### 职责归属

玩家进入/退出的追踪，**必须在服务器端的GameMode中完成**，遵循服务器权威原则。

### 实现方式

1. 重写`AGameMode::PostLogin`：玩家加入时调用，玩家数+1
2. 重写`AGameMode::Logout`：玩家退出时调用，玩家数-1
3. 玩家数量变化时，通过GameState同步给所有客户端

```
void ALobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    
    // 获取当前玩家数量
    int32 PlayerCount = GameState.Get()->PlayerArray.Num();
    
    // 达到人数上限可自动开始游戏
    if (PlayerCount >= MaxPlayers)
    {
        // 服务器统一切换关卡
        ServerTravel("/Game/Maps/GameMap");
    }
}
```

> 
> 注意：这部分逻辑不属于会话子系统，属于游戏关卡逻辑，和会话系统是解耦的。

---

## 02.24 通往大厅（Path to Lobby）

### 设计目的

把大厅关卡的路径做成可配置的变量，避免硬编码在代码里，让插件使用者可以自由指定自己的大厅关卡。

### 实现方式

在子系统中添加可配置的成员变量，支持在项目设置或蓝图中修改：

```
UPROPERTY(EditAnywhere, Category = "Multiplayer Sessions")
FString LobbyPath = "/Game/Maps/Lobby";
```

创建会话成功后，使用这个变量进行关卡跳转，而不是写死路径：

```
World->ServerTravel(LobbyPath + "?listen");
```

---

## 02.25 打磨菜单子系统（Polishing the Menu Subsystem）

### 1. 会话销毁处理

- 新增`DestroySession`接口和对应委托
- 返回主菜单时自动销毁当前会话，避免残留会话导致无法再次创建
- 退出游戏时确保会话销毁

### 2. 按钮状态管理

- 发起异步操作后立即禁用按钮，防止玩家重复点击导致多次请求
- 操作成功/失败后，根据状态恢复按钮可用性
- 加入Quit按钮，支持退出游戏功能

### 3. 健壮性优化

- 所有接口调用前都做空指针检查
- 增加错误日志输出，方便调试
- 处理边界情况：比如搜索结果为空、加入会话超时、网络断开等

---

## 核心知识点总结

### 两层委托的本质区别

| 委托层级 | 定义位置 | 绑定/解绑时机 | 作用 |
| --- | --- | --- | --- |
| 底层原生委托 | `IOnlineSession` | 子系统初始化/销毁时 | 接收平台异步操作结果 |
| 对外自定义委托 | 自定义Subsystem | Widget构造/销毁时 | 向UI层广播业务结果 |

### 委托设计的核心原则

1. **谁绑定，谁解绑**：生命周期严格对应，避免内存泄漏和空指针崩溃。
2. **向上只传必要信息**：子系统把底层复杂参数处理后，只把UI需要的简单参数（成功/失败、结果码）广播出去。
3. **解耦是最终目的**：UI层完全不知道Steam、OSS的存在，只和子系统交互，更换平台时UI代码零修改。