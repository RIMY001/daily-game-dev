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

## 02.11 加入会话（Joining the Session）

玩家选中某个搜索结果后，就可以发起加入会话的请求，流程同样是「异步请求+委托回调」。

### 完整加入流程

#### 1. 绑定加入完成的委托

```
FDelegateHandle JoinSessionCompleteHandle;
void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

// 绑定逻辑
FOnJoinSessionCompleteDelegate JoinDelegate;
JoinDelegate.BindUObject(this, &UYourClass::OnJoinSessionComplete);
JoinSessionCompleteHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(JoinDelegate);
```

#### 2. 发起加入请求

传入选中的搜索结果：

```
// SearchResult是从搜索结果里拿到的单个房间
bool bStarted = SessionInterface->JoinSession(0, NAME_GameSession, SearchResult);
```

#### 3. 回调中处理连接

加入成功后，需要获取连接字符串，让客户端旅行到服务器地图：

```
void UYourClass::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
    // 清理委托
    if (SessionInterface.IsValid())
    {
        SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
    }

    if (Result == EOnJoinSessionCompleteResult::Success)
    {
        // 获取平台专用的连接字符串
        FString ConnectString;
        if (SessionInterface->GetResolvedConnectString(NAME_GameSession, ConnectString))
        {
            // 让本地玩家控制器旅行到服务器
            APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
            if (PlayerController)
            {
                PlayerController->ClientTravel(ConnectString, TRAVEL_Absolute);
            }
        }
    }
    else
    {
        // 加入失败，处理错误
        UE_LOG(LogTemp, Warning, TEXT("加入会话失败"));
    }
}
```

### 核心说明

- `GetResolvedConnectString`会根据平台自动生成正确的连接地址（Steam下是Steam网络的连接串，不是普通IP）。
- `ClientTravel`是客户端切换地图、连接服务器的标准方式，和服务器端的`ServerTravel`对应。
- 加入成功后，客户端会自动加载服务器的地图，完成整个多人连接流程。

---

