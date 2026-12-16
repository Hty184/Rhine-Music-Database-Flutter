# RHINE MUSIC DATABASE · Android 中文说明

**0.1231.1271 空间音频版** · 2026-12-16

RHINE MUSIC DATABASE 是一个非官方的《明日方舟》「莱茵生命：访问」风格跨平台音乐终端。Android 版由 Flutter 界面与同进程 Qt 原生能力组成，提供多音乐来源、搜索、歌单、播放队列、歌词、插件和系统媒体控制。本版在**行动模式**中新增了可替换的空间渲染器。

> **先看这三点**
>
> 1. Android 实际可用的音乐来源是 **5 个**：塞壬唱片（内置）与网易云音乐、QQ 音乐、酷狗音乐、波点音乐（后四者为插件市场插件）。**本地音乐与「官方客户端」入口在 Android 版不可用。**
> 2. 本版最终 APK 使用维护者**个人 release 签名**，与官方包签名不同。如果手机里已有同包名的官方版或旧版，**请先卸载旧版再安装本版**（卸载会清空应用数据）。
> 3. 「Apple 风格」「Sony 风格」是**风格化参数 HRTF 模拟**，不是 Apple 或 Sony 的官方渲染器/算法，不含厂商闭源数据。APK 文件名、大小、SHA-256 与 CI 信息见 [RELEASE-NOTES.md](./RELEASE-NOTES.md)。

本文用以下方式区分事实强度：

- **源码/文档核对**：直接对照构建提交的源码与仓库文档，不等于运行验证。
- **已验证**：有实际命令、日志或产物记录。
- **未验证**：尚无运行结果，不能当作「通过」。

---

## 1. 项目与版本

| 项目 | 内容 |
| --- | --- |
| 应用名称 | RHINE MUSIC DATABASE（非官方复刻） |
| 本版显示名 | **0.1231.1271 空间音频版** |
| versionName / versionCode | `0.1231.1271` / `12311271`（源码 `pubspec.yaml`：`0.1231.1271+12311271`） |
| 包名 | `rhine.music.database` |
| Release tag | `v0.1231.1271-spatial.1` |
| 本版分支 / 构建提交 | `feature/android-spatial-audio` / `f3a0b38`（上游基线 `1d6c198`） |
| 系统与架构 | Android 9（API 28）及以上，仅 `arm64-v8a`；需 OpenGL ES 3.0 |
| 发布 APK 签名 | 维护者个人 release 签名（非 debug，非 GitHub Actions 未签名产物） |
| 本版发布页（Tag） | <https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1271-spatial.1> |
| 本版源码（Tag） | <https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/v0.1231.1271-spatial.1>（Tag 在文档提交后创建） |
| 本版源码（分支） | <https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/feature/android-spatial-audio> |
| 上游仓库 | <https://github.com/Rhine-Music-Database/Rhine-Music-Database-Flutter> |

> **Tag 与构建提交的关系：** Tag 指向的最终提交在构建提交 `f3a0b38` 之上仅追加文档（`README-zh.md`、`RELEASE-NOTES.md`、`README.md`）；APK 由 `f3a0b38` 的 Actions run 构建，Tag 指向的文档提交不是 CI head。

本版改动集中在**行动模式的音频链路**：Flutter 侧的选项、持久化与设置页，以及 Flick 音频引擎内新增的空间渲染处理。驻派模式不显示该选项，仍使用原有 Qt 播放链路。

**非官方声明：** 本项目为非官方衍生作品，与 Apple、Sony、鹰角网络（Hypergryph）等均无隶属、合作或背书关系。《明日方舟》与「莱茵生命」的名称、标志、原作视觉设计及相关权利归各自权利人所有。「Apple 风格」「Sony 风格」仅用于描述调音倾向，不代表厂商官方算法或产品；相关商标归其权利人所有。

---

## 2. 功能清单

以下为 Android 版的实际能力范围；第三方平台的细分能力取决于已安装插件所声明的功能。

### 2.1 音源、搜索与资料库

- **五大音源**：内置的塞壬唱片，以及通过插件市场安装的网易云音乐、QQ 音乐、酷狗音乐、波点音乐（详见第 3 节）。
- 歌曲、专辑、歌单、歌手的搜索与分页；歌手的歌曲分页与发行专辑。
- 每日推荐、推荐歌单、排行榜、新专辑、分类歌单（取决于平台插件）。
- 喜欢歌曲与收藏歌单、专辑、歌手；创建、重命名、删除自己歌单；歌曲加入或移出歌单（取决于平台插件与登录状态）。
- 播放历史、搜索历史与偏好持久化。

### 2.2 播放、歌词与系统集成

- 驻派模式：Android 系统 `MediaPlayer` 播放、暂停、切歌、跳转与音质选择；原生 3D 资料库与 Qt 界面。
- 行动模式：Flick 音频引擎（Rust / Oboe）播放，不提供 3D 界面。
- 两个模式均具备：播放队列、后台播放、通知栏与锁屏媒体控制，耳机/蓝牙按键与音频焦点处理。
- 歌词与逐句滚动；关联 MV 的版本选择与独立播放页（取决于平台与内容）；评论浏览（支持评论功能的来源/插件）。
- 登录平台的播放生命周期与听歌时长上报（按真实播放状态同步；上报失败不影响播放）。

### 2.3 行动模式的音频能力

- Flick Rust/Oboe 音频链路、USB DAC（UAC2）直传，以及「高级音频设置」中的 Engine / EQ / Dynamics / FX / Volume 等音频参数。
- DSP、AutoEQ、动态频段，以及**本版新增的空间渲染器**（第 6 节）。
- 播放页实时输出采样率、位深、声道与码率（以页面实际显示为准）。
- 与驻派模式共用账号与插件目录；支持插件登录与平台设置。

### 2.4 插件与界面

- 插件市场：安装、启用/关闭、更新、回滚、卸载已安装插件。
- 亮色/暗色界面、减少动效等偏好；支持模式切换（驻派模式 ↔ 行动模式）。

### 2.5 Android 版不提供或未实现

| 项目 | 现状 | 说明 |
| --- | --- | --- |
| 本地音乐 | **不可用** | Android 能力矩阵关闭 `localMusic`；行动模式的平台列表不包含「本地音乐」，驻派模式也不提供本地扫描 |
| 「官方客户端」入口 | **不可用** | Android 关闭 `officialPlayback`，面板内仍可正常播放，但不跳转官方客户端 |
| 桌面端能力 | 不适用 | 窗口控制、桌面歌词、应用音量等属于其他平台 |
| 云盘、电台 | 未实现 | 上游 README 中亦标记为未实现 |
| 「从文件导入插件」 | 未接入 | 当前 Android 代码仅支持从插件市场安装；驻派模式点导入会提示「从文件导入插件尚未接入：本版只从市场安装」 |
| 音乐下载 / 离线曲库 | 不提供 | 音频与图片由各来源、各账号权限决定 |

> 上游 README 中「默认支持塞壬唱片和本地来源」是通用/桌面口径。Android 版的本地音乐与官方客户端入口在上层被关闭，以本节为准。

---

## 3. 五个音源与插件

Android 实际可用的内容来源是 **1 个内置来源 + 4 个市场插件**。

| 音源 | 形态 | 登录方式（按当前源码/插件声明） | 说明 |
| --- | --- | --- | --- |
| **塞壬唱片** | 内置，无需安装 | 不支持登录 | 官网曲库；名称 `MONSTER SIREN`；可匹配可用评论来源 |
| **网易云音乐** | 插件市场插件 | 扫码登录；手机号 + 短信验证码（宿主显示「手机号登录」） | 六条登录路径中唯一的短信路径 |
| **QQ 音乐** | 插件市场插件 | 扫码：手机 QQ 或微信 | 两条扫码通道；无短信登录 |
| **酷狗音乐** | 插件市场插件 | 扫码：标准版 / 概念版（酷狗概念版） | 两个版本各自有二维码入口；无短信登录 |
| **波点音乐** | 插件市场插件 | 以当前插件声明的登录方式为准 | 与另外三个第三方平台一样由插件提供能力；本版未逐项核对其登录方式 |

**插件安装与更新（行动模式）：**

1. 底部导航进入「设置」→「插件管理」→ 在「插件市场」选择要安装的插件。
2. 进入插件详情，点「安装」；安装完成后可使用「启用插件」开关、更新（「更新至 x.x」）、「回滚」、「卸载」。
3. 驻派模式在「设置 → 插件管理」中同样提供插件市场；已安装插件的详情与操作入口以页面为准。

**说明：**

- 四个第三方平台**不随安装包预装**，需要联网从插件市场安装；列表、版本和可用功能会随市场/上游变化。
- 当前 Android 版不支持从本地文件导入插件（见第 2.5 节）；不要按桌面版的方式寻找 `.rhineplugin` 导入入口。
- 插件提供的搜索结果、音质、评论、MV、扫码登录可用性等均由该插件及其上游服务决定；插件无法使用时，优先检查插件是否已安装/启用、网络与上游状态。

---

## 4. 安装与更新

### 4.1 安装前确认

- 系统：**Android 9（API 28）及以上**；CPU 架构：**仅 `arm64-v8a`**（没有 32 位或 x86 包）。
- 设备需支持 OpenGL ES 3.0；当前 Flutter 宿主清单未声明安装期 GLES 过滤。
- 需要网络连接；首次启动需等待资源解包。
- 请只从本版发布页下载 APK，并按 [RELEASE-NOTES.md 的 APK 校验信息](./RELEASE-NOTES.md#6-apk-校验信息) 核对文件名、大小、SHA-256 与签名证书。

### 4.2 安装步骤

1. 在发布页下载最终的签名 APK。
2. 按 [RELEASE-NOTES.md 第 6 节](./RELEASE-NOTES.md#6-apk-校验信息) 的命令计算 SHA-256，与发布页/更新日志登记值一致后再继续；不一致请删除文件并重新下载。
3. 按系统提示允许当前浏览器或文件管理器「安装未知应用」。
4. 打开 APK 并确认安装。若系统给出未知来源/个人签名风险提示，请在确认来源与哈希无误后选择继续。
5. 安装完成后，从桌面图标 **RHINE MUSIC DATABASE** 启动，并按第 5 节完成首次启动。

### 4.3 更新：什么情况下必须先卸载旧版

**关键前提：本版是维护者个人 release 签名，不是 debug 签名，也不是 CI 未签名产物；它与官方版本的签名不同。** 如果手机里已有包名同为 `rhine.music.database` 的官方版或旧版，直接安装本版会因「签名不一致 / 应用未安装」失败。**请先备份必要信息并卸载旧版，再安装本版。**

| 已安装的版本 | 能否直接覆盖安装 | 说明 |
| --- | --- | --- |
| 同包名、**同一签名证书**、versionCode ≤ 12311271 | 按 Android 规则可以 | 数据通常保留；**本版未做真机覆盖验证**，是否同钥以每次发布的证书指纹为准 |
| 同包名、**不同签名**（官方版、旧版官方包、其他签名构建） | **不能** | 先卸载旧版（清数据），再安装本版 |
| 不同包名 | 不会覆盖 | 系统视为两个应用，可并存；旧版数据不会迁移 |
| 同包名但已装 versionCode 更高 | 通常不能（降级） | 先卸载旧版再安装 |

**卸载旧版会清除：** 登录状态与凭据、本机设置（含空间渲染器、主题、音频参数）、已安装插件、搜索/播放历史、队列与缓存等应用私有数据。应用设置了 `allowBackup=false`，不提供系统云备份自动恢复；卸载前请确认记得各平台登录方式（例如能否接收短信），并准备好重新安装插件、重新登录。已保存到系统相册的封面图片不受影响。

**关于 GitHub Actions：** 本版最终可安装 APK 由维护者在本地使用**个人 release 签名密钥**签名。GitHub Actions 不持有该私钥，其构建产物是未签名 artifact（名称含 `unsigned`，如 `RMD-12311271-android-arm64-v8a-unsigned`），**不是本版安装包**，不能直接安装或拿来覆盖旧版。签名密钥、口令与 keystore 文件绝不进入仓库或文档。

后续版本若继续使用同一把个人 release 密钥，按 Android 机制可在同包名且 versionCode 不降低时覆盖升级；请以每次发布说明和 APK 证书指纹为准，不要默认所有「空间音频版」构建都可互覆盖。

### 4.4 从源码构建的人请注意

- 正式入口是 `npm run build:flutter:android`，**不要**直接运行裸 `flutter build apk`（会跳过 Qt 资源、native 编译、ABI 分片、版本码校正与 APK 审计）。
- 从源码构建前，先执行 `git submodule update --init --depth 1 third_party/Flick`（Qt 子模块见第 12 节）。若 `third_party/Flick` 没有 `.git`（如直接解压的 tarball 副本），构建脚本会跳过 0001/0002 补丁，产物不含空间渲染器；GitHub Actions 工作流已显式检出 Flick 子模块，不受此影响。
- 直接在本机构建且没有配置发布密钥文件时，脚本会使用 `output/android-work/debug.keystore` 的调试签名。该包只适合本机侧载，**不是本版发布的签名包**，也不能覆盖正式版。
- 完整的环境依赖、签名和构建步骤见 [构建方式](#12-源码与构建方式) 与 [RELEASE-NOTES.md](./RELEASE-NOTES.md#8-源码与构建方式)。

---

## 5. 首次启动、权限与登录

### 5.1 首次启动流程

1. 从桌面图标启动后，首先读取使用模式。首次安装（或清除应用数据后）会出现「选择使用模式」页面，包含两个选项与界面原文说明：
   - **驻派模式**：与其他平台相似，界面提示「处理器建议：骁龙 8 Elite 及以上」；提供 Qt 3D 界面。
   - **行动模式**：针对音频链路增强，不提供 3D 界面。**空间渲染器仅在此模式可用。**
   - 另有「退出」按钮。模式选择会持久化，之后启动直接进入已选模式。
2. 首次启动可能出现较长时间的白屏（首次解包约 45 MB 资源，通常十几秒；版本或提交变化后的首次启动也可能出现）。行动模式在地区探测时可能出现最长约 3 秒的黑屏。请耐心等待，不要在这段时间内强制关闭。
3. 按地区规则处理数据传输许可（见 5.2）。同意并进入后，界面会按所选模式加载。
4. 切换模式：在「设置」→「模式切换」中选择另一模式并保存，然后**完全退出应用**（从最近任务中划掉），再从桌面图标冷启动。仅回到桌面或切到后台不会切换模式；当前会话会保持原模式。界面会提示「请完全退出应用，再从桌面图标启动以应用变更。」

### 5.2 数据许可（仅中国大陆与欧盟会弹窗）

| 地区规则 | 弹窗标题 | 主要内容 | 按钮与结果 |
| --- | --- | --- | --- |
| 中国大陆 | **隐私与数据传输许可** | Microsoft Clarity 与腾讯 Bugly；弹窗说明可能收集的信息、数据可能传输至中国境外、仅适用于中国大陆联网使用 | 「同意」→ 记录同意并启动对应 SDK、进入应用；「退出」→ 关闭应用 |
| 欧盟 | **Data Transfer Consent** | Microsoft Clarity 去标识化交互数据，传输至欧盟以外服务器；不同意则应用关闭且不上传 | 「Agree」→ 同意并继续；「Exit」→ 关闭应用 |
| 其他地区、地区探测失败或超时 | 不弹窗 | 直接继续；启动 Clarity（other 路径），不启动 Bugly | — |

中国大陆/欧盟用户未同意前不会进入业务界面；其他地区与探测失败/超时路径没有弹窗，直接继续。同意记录保存在应用私有存储中。完整措辞以应用内弹窗为准。Clarity 在所有允许路径（含中国大陆、欧盟及其他地区路径）上启用，Bugly 仅在中国大陆路径启用；Clarity、Bugly 的初始化受启动同意门和地区规则约束。登录凭据、完整搜索词、私人音乐库内容、截图与原始日志不进入普通诊断采集范围。

### 5.3 权限说明

| 权限/能力 | 何时申请、为何需要 | 拒绝后的影响 |
| --- | --- | --- |
| 通知 `POST_NOTIFICATIONS`（Android 13+） | 首次开始播放时申请，用于媒体通知/播放控制 | 不显示播放通知；媒体播放与耳机/蓝牙按键控制不因此失效 |
| 存储 `WRITE_EXTERNAL_STORAGE`（仅 Android 9 / API 28） | 首次保存封面到相册时按需申请；Android 10+ 通过 MediaStore 保存，无需该权限 | 无法保存封面；不影响播放 |
| USB 主机（系统 USB 授权） | 连接 USB DAC 等设备时由系统弹出授权；`usb.host` 不是必需特性 | 无法使用 USB DAC；其他功能不受影响 |
| 网络访问 | 访问插件 API、封面/音频/MV 与插件市场 | 无法在线使用、无法安装插件 |

- 应用**不做本地音乐扫描**，因此不申请读取音乐库/存储的广泛权限；不要期待首次启动就申请存储权限。
- Android 13 以下不会申请通知运行时权限；Android 9 以外不会申请上述存储权限。
- 未在清单中看到通讯录、位置、相机、麦克风等权限；若未来版本新增，以应用内说明和发布日志为准。

### 5.4 登录

登录是可选功能：不登录也能浏览、搜索和播放公开内容；喜欢/收藏、个人歌单与部分推荐需要登录平台。应用**不读取浏览器或官方客户端的登录信息**。

**入口：**

- **行动模式**：底部「设置」→ 顶部当前音乐平台卡片/「我的」→ 登录；按页面提示选择登录方式。
- **驻派模式**：在平台面板的登录入口操作（按钮对应「登录账号」/「登录」等，随界面状态变化）。

**各平台方式：**

- 网易云音乐：扫码，或切换为手机号 + 短信验证码登录（宿主显示「手机号登录」）。这是当前六条登录路径中唯一的短信方式。
- QQ 音乐：手机 QQ 扫码，或微信扫码（两条通道）。
- 酷狗音乐：标准版扫码，或切换到「酷狗概念版」后扫码；两个版本分别保存登录身份。
- 波点音乐：以当前已安装插件声明的登录方式为准。
- 塞壬唱片：无需/不支持登录。

**安全提示：** 登录二维码、短信验证码和 Cookie 属于敏感凭据。不要在截图、Issue、群聊中分享；应用把原始认证记录保存在 Android 应用沙箱的平台凭据接口，会话、插件、搜索/播放历史保存在应用私有目录。退出登录、卸载应用都会清除部分或全部本地凭据（具体以操作结果为准）；清除缓存不会删除主题、账号、插件安装记录或用户显式保存的数据。

---

## 6. 空间渲染器

### 6.1 这是什么

本版为行动模式新增了一个**可替换的空间渲染器（Spatial Renderer）**：在双声道立体声进入输出设备前，用参数化双耳（stereo → binaural）模型加入 ITD/ILD、头影滤波、耳廓染色与早期反射，得到带方向感和空间感的声音。

> **明确声明：** 这里的「Apple 风格」「Sony 风格」是**风格化的参数 HRTF 模拟**，用于描述调音倾向；**不是 Apple 或 Sony 的官方渲染器/算法**，**不使用、未嵌入、也未从两家的专有/商标空间音频数据、脉冲响应或代码衍生**，与两家公司无隶属、合作或认可关系。所选风格不代表相应厂商产品或官方音效。

> **界面声明原文：**「以下为风格化 HRTF 模拟，并非 Apple 或 Sony 官方渲染器/算法，不含厂商闭源数据。」

### 6.2 在哪里设置

**行动模式**：底部导航「设置」→「高级音频设置」→ 顶部标签切换到「FX」→「空间渲染器」（区块标题「空间渲染器」，caption `SPATIAL RENDERER`）。

- 该页标题为「声学调音和音频链路」，并有提示「只在当前模式生效 / 其他模式使用默认音频链路和参数」。
- 「驻派模式」没有该设置；行动模式之外仍使用原有的默认音频链路与参数。
- 与「启用 FX」开关**相互独立**：关闭「启用 FX」不会关闭空间渲染器；开启后 payload 的 `enabled` 与 `requiresSession` 为 true。实际 DSP 只在已有播放音频会话时应用，否则等待音频会话（链接层状态为 `LiteDspStatus(message: '等待音频会话')`，设置页只显示「等待」）。要停用空间渲染器，请把它切回 Off。

### 6.3 四个选项

| 选项 | 内部级别 | 卡片说明（界面原文） | 默认 |
| --- | --- | --- | --- |
| **Off** | 0 | 关闭，保持原始立体声 | ✅ |
| **Apple 风格** | 4 | 清晰聚焦、通透明亮，适中声场 | |
| **Sony 风格** | 5 | 宽广厚实、氛围感强，低频更饱满 | |
| **Studio 中性** | 6 | 中性克制、轻微声场，音染最小 | |

- 内部映射沿用 Flick 的 crossfeed 级别：0 = Off，4 = Apple 风格，5 = Sony 风格，6 = Studio 中性。1–3 是旧的 BS2B 档位，保留兼容但不在此界面提供。
- 四档的参数取向（以 `spatial.rs` 为准；单位 dB 是滤波器/增益参数，不是整链实测频响）：
  - **Apple**：30° 虚拟扬声器、2 条短反射；耳廓滤波 5.6 kHz +2.0 dB、10 kHz 高架 +1.5 dB、8.8 kHz −1.0 dB（Q 2.4）；`wet_mix` 0.80；低频管理 170 Hz、+1.0 dB。
  - **Sony**：44° 虚拟扬声器、4 条反射；耳廓滤波 140 Hz 低架 +2.0 dB、2.6 kHz +1.2 dB、9.5 kHz 高架 +2.0 dB、7.2 kHz 窄峰 −1.8 dB（Q 1.8）；`wet_mix` 0.88；低频管理 150 Hz、+2.5 dB。
  - **Studio 中性**：18° 虚拟扬声器、2 条轻微反射；耳廓滤波 6.5 kHz +0.3 dB、11.5 kHz 高架 +0.5 dB；`wet_mix` 0.62；低频管理 200 Hz、0 dB（无低频架）。
- `wet_mix` 是湿声占比：`out = in × (1 − wet_mix) + wet × wet_mix`，其中 `wet` 是双耳直达、头影、耳廓滤波、早期反射与低频管理合成的湿声信号。低频管理增益只加入湿声路径并会被 `wet_mix` 再次缩放；presence 峰、搁架等增益都是调音参数，不是实测频响。
- 以上是算法参数与调音目标，不是声学测量结论，也不是官方参数。
- 选择会立即写入并持久化；重启应用后保留。旧版配置没有该字段时默认 Off。
- 每个选项的具体听感由所选参数配置决定，受耳机、音源、录音与个人听感影响；**本版尚未完成真机听感或客观测量验证**，不承诺与任何厂商设备或其他播放器的效果相同，也不保证「一定更宽/更好听」。

### 6.4 实现概要（便于核对）

- Rust 侧实现位于 `third_party/Flick/rust/src/audio/spatial.rs`，由 Flick 的 `audio_set_crossfeed` 级别 4–6 进入既有 DSP 链；未新增 FFI 或第三方依赖。
- 模型：两个虚拟扬声器位于听者前方一定角度；同侧直达；对侧使用 Woodworth 球头近似计算随角度增长的 ITD，并用双极点头影低通模拟 ILD/高频衰减；每耳用少量 RBJ biquad（搁架/峰值）模拟耳廓/耳道染色；最多 4 个阻尼、分数延迟的早期反射抽头；低频汇总为单声道加入湿声路径（低频管理）；最后经干湿混合与平滑无记忆软限幅（0.75 以下线性，上限 0.98）。
- 实时性：仅在初始化/采样率变化时分配；`process` 在交错的 f32 立体声缓冲上原地处理，实时路径不分配内存；左右耳处理对称；非立体声缓冲不改动；分数延迟环按 40 ms 名义时长计算容量并向上取 2 的幂（至少 64 帧），实际容量 ≥ 40 ms；采样率变化导致容量变化时在重绑定时重新分配。不同风格主要改变虚拟扬声器角度（由此得到 ITD、影响 ILD 频率分布的头影低通截止与对侧增益）、耳廓滤波器组合、反射抽头、湿声占比与低频管理等参数。
- 这是一套**自研的参数化双耳模型**，只采用公开的声学近似（如 Woodworth 球头公式）与常规 RBJ 滤波器；没有使用 Apple/Sony 的闭源 HRTF 数据、脉冲响应、算法实现或商标素材，也没有加载第三方 HRTF 数据集。
- 具体参数与实现以源码和补丁为准；文档不替代代码审计，也不构成声学测量结论。

### 6.5 与 Bit-perfect / 原始流模式的关系

- **Bit-perfect / 原始流模式会旁路全部软件 DSP，包括空间渲染器。** 此时即使界面仍显示所选风格，也不会被应用：`applyDsp` 返回的 `LiteDspStatus.skipped` 会记录整套 DSP 的通用旁路原因「Bit-perfect/原始流模式会旁路软件 DSP，以保证数据逐位输出」（此时 `applied` 为空，但 `skipped` 不会因此为空）；若所选非 Off，再追加「空间渲染器（Apple 风格 / Sony 风格 / Studio 中性）已跳过：Bit-perfect/原始流模式旁路软件 DSP」。同时仍会向 Flick 发送 crossfeed 级别 0（关闭）。**所选为 Off 时不会有空间渲染器专属的 applied/skipped 条目，但通用旁路 skipped 仍会存在。** FX 卡片底部明确写着：「Bit-perfect / 原始流模式会旁路空间渲染器，以保证逐位输出。」
- **`skipped` 明细不在正常页面展示。** 它只用于内部状态：`lite_audio_engine_section.dart:63` 以 `dsp.active || dsp.skipped.isNotEmpty` 决定是否显示「播放引擎」标题；设置页状态只按 `dspStatus.active`（即 `applied.isNotEmpty`）显示「处理中」，否则显示「等待」。所以用户不会在界面上看到「已跳过」原因或 skipped 列表，需要自行确认没有启用 Bit-perfect/原始流模式。
- 正常（未启用 Bit-perfect/原始流模式）路径下，`applied` / `skipped` 是整套 DSP 各阶段（均衡器、压缩器、限制器、空间与时间 FX、卷积、空间渲染器、扩展音量等）的汇总，并非只描述空间渲染器。现有自动化测试覆盖 Bit-perfect/原始流 + Apple 风格，未单独覆盖 Bit-perfect/原始流 + Off 的 `skipped` 组合。
- 需要空间渲染器时，请关闭 Bit-perfect/原始流模式（以及触发直通 DSP 的其他输出设置，若有）。反过来，**未启用 Bit-perfect/原始流模式时**，开启空间渲染器后音频会经过软件 DSP，**不再处于逐位直通的 bit-perfect 状态**；若启用了 Bit-perfect/原始流模式，整个渲染器被旁路，即使选了风格也不生效。
- Off 仅表示空间渲染器不做处理；其它 DSP 是否处理取决于「启用 FX」、EQ、Dynamics、卷积等各自设置。

### 6.6 尚未验证

- 尚未在真机上完成四个选项的切换、持久化、与「启用 FX」相互独立、Bit-perfect 旁路、切模式后 Off 等端到端验证。
- 尚未做客观测量（频响、串扰、延迟、失真）或盲听/听感评测；没有苹果/索尼设备的对照结论，也没有「官方音效」等效结论。
- 尚未验证所有耳机/蓝牙/USB DAC/采样率组合下的稳定性、延迟与音质；不能从代码存在推断这些场景已工作。
- 本版尚未完成真机验证；完整验证范围与未验证项见 [RELEASE-NOTES.md 第 7 节](./RELEASE-NOTES.md#7-验证范围与未验证项)。

---

## 7. 设置路径速查

以下路径以行动模式为主；驻派模式的同一功能可能在设置弹层/面板中，入口名称略有差异。

| 我想…… | 路径 |
| --- | --- |
| 切换驻派/行动模式 | 设置 → 模式切换 → 选择 → 保存 → **完全退出应用** → 从桌面图标冷启动 |
| 进入空间渲染器 | 设置 → 高级音频设置 → **FX** → 空间渲染器 |
| 调 EQ、动态、卷积、音量等 | 设置 → 高级音频设置 → 对应 Engine / EQ / Dynamics / FX / Volume 标签 |
| 查看或切换当前音乐平台 | 行动模式：设置 → 顶部音乐平台卡 →「切换平台」 |
| 登录 / 退出登录平台 | 行动模式：设置 →「我的」/ 音乐平台卡 → 登录或退出；驻派模式：平台面板登录入口 |
| 安装/启用/更新/回滚/卸载插件 | 设置 → 插件管理 → 插件市场或已安装插件 |
| 切到其他模式查看空间选项 | 空间渲染器只在行动模式提供；驻派模式没有此选项 |
| 看当前模式/设置为何没生效 | 行动模式的高级音频设置只对行动模式生效；模式切换后需完全退出冷启 |

> 注意：行动模式与驻派模式各有界面与设置入口。若在驻派模式找不到「高级音频设置」「空间渲染器」或「插件管理」的某个入口，请先确认当前模式；这通常不是功能缺失，而是该模式不提供。

---

## 8. 常见问题

**Q1：为什么找不到「本地音乐」？**

Android 版关闭了本地音乐能力（`localMusic = false`），资料库和设置不会出现本地来源；当前只有塞壬唱片与四个市场插件。本地音乐扫描不在本版支持范围内。上游 README 的「本地来源」是通用/桌面口径。

**Q2：为什么没有「打开官方客户端」？**

Android 版关闭了官方客户端跳转（`officialPlayback = false`）。插件面板内仍可直接播放，只是不会打开 QQ 音乐、网易云音乐等官方 App。

**Q3：安装提示「应用未安装」或「签名不一致」怎么办？**

确认下载的是本版发布页的最终 APK，且 SHA-256 一致。若手机上已装同包名 `rhine.music.database` 的官方版/旧版，本版因签名不同无法覆盖：请备份需要的信息后**卸载旧版，再安装本版**（卸载会清数据）。不要把 GitHub Actions 的 `unsigned` artifact 当作安装包；它不是本次的发布签名。

**Q4：升级后账号、插件和设置都没了？**

如果你先卸载了旧版，这是预期结果：卸载会清空应用私有数据；`allowBackup=false`，不会从系统云备份自动恢复。重新安装插件、重新登录并设置即可。已保存到系统相册的封面图不受影响。

**Q5：切换了空间渲染器，但听不出区别？**

请依次确认：① 当前是**行动模式**（驻派模式没有该选项）；② 路径是「设置 → 高级音频设置 → FX → 空间渲染器」，且选中的不是 Off；③ 没有启用 Bit-perfect/原始流模式（会旁路软件 DSP；页面不会单独提示「已跳过」，内部 `skipped` 明细也不显示）；④ 已建立可应用 DSP 的播放音频会话（无会话时设置页只显示「等待」，`applied` 为空）。仍无差别时，请附上机型、Android 版本、耳机/输出设备、音源、所选风格与是否 Bit-perfect 反馈。该功能**尚未完成真机听感验证**，不排除存在缺陷。

**Q6：开启空间渲染器后，是不是就不再是 bit-perfect 了？**

未启用 Bit-perfect/原始流模式时，是。空间渲染器属于软件 DSP；开启后音频经过双耳处理、干湿混合与软限幅，并非逐位直通。若需要 bit-perfect/原始流输出，请选 Off 或启用 Bit-perfect/原始流模式（后者会旁路空间渲染器，所选风格不生效）。在 Bit-perfect/原始流模式下，`applied` 为空，但内部 `skipped` 仍会记录整套 DSP 的通用旁路原因；选 Off 只是没有空间渲染器专属的 skipped 记录。这些明细不在正常页面展示。

**Q7：首次启动长时间白屏/黑屏，是卡死了吗？**

首次安装后要解包约 45 MB 的资源，通常需要十几秒甚至更久；之后版本或提交变化也可能重新解包。行动模式地区探测可能再黑屏最多约 3 秒。请先等待。若长时间无响应，可尝试重启设备后再启动，并确认包来自本发布页；仍无法启动时请反馈机型和步骤。**本版尚未完成真机启动验证**。

**Q8：为什么启动时弹许可窗口？拒绝会怎样？**

仅中国大陆和欧盟会弹窗（见 5.2）；其他地区、地区探测失败或超时会不弹窗直接继续，并启动 Clarity（不启动 Bugly）。在中国大陆/欧盟，拒绝（「退出」/「Exit」）会关闭应用，不会进入业务界面，也不会上传对应 SDK 数据；同意后才会初始化对应 SDK。详细收集项见弹窗原文。

**Q9：第三方音源为什么搜不到歌/登录不了/播放失败？**

先检查该平台的插件是否已安装并启用、是否需要登录、网络是否可达，以及插件市场是否有更新。平台接口、版权与账号权限由各平台及插件提供，应用不提供下载，也不保证所有歌曲可播放。可尝试切换来源或更新/回滚插件后重试。

**Q10：怎样安装第三方音源？能从文件导入插件吗？**

行动模式：设置 → 插件管理 → 插件市场 → 选择插件 → 安装。当前 Android 版**不支持从文件导入插件**（驻派模式会提示尚未接入）。请勿从非官方渠道安装来历不明的插件包。

**Q11：清缓存会退出登录吗？**

清缓存不会删除主题、账号、插件安装记录或用户显式保存的数据；它主要清理缓存内容。若要彻底清除登录与设置，请退出登录、卸载应用或在系统设置中清除应用数据（这些操作可能不可恢复）。

**Q12：怎么反馈问题？**

见第 12 节。请附：APK 版本/文件名与 SHA-256、设备型号与 Android 版本、当前模式、音源、复现步骤和截图（**不要包含账号、验证码、Cookie、二维码、手机号等隐私**）。空间渲染器问题请额外注明所选风格、是否 Bit-perfect/原始流、耳机或 USB DAC 型号。

---

## 9. 验证状态

以下区分已经执行的静态核对、本机自动化检查与尚未验证的项目；完整命令与证据见 [RELEASE-NOTES.md 第 7 节](./RELEASE-NOTES.md#7-验证范围与未验证项)。本版**尚未进行真机安装、听感、性能或兼容性验证**；APK 与 CI 信息见 [RELEASE-NOTES.md 第 6 节](./RELEASE-NOTES.md#6-apk-校验信息)。

| 项目 | 当前状态（2026-12-16） |
| --- | --- |
| 源码/文档核对（音源、能力、权限、同意门、设置路径、渲染器接入） | 已做（静态核对） |
| Flutter 静态分析与空白检查 | **已做（局部）**：对 10 个改动/相关文件执行 `dart analyze` → `No issues found!`（exit 0）；`git diff --check` → exit 0。目录级 `dart analyze lib/lite/audio test/lite/audio` 仅有 1 条既有 warning（`lite_audio_engine_section.dart:270` 的 `_engineName` 未使用，该文件本次未改）；未单独运行 `dart format` 检查 |
| Flutter 测试（本次 `test/lite/audio` 范围，共 82 项） | **已通过（局部范围，2026-12-16 复跑）**：首轮 69 pass / 11 fail（10 项 pending timer、1 项测试替身缺 getter）；修复后另暴露 1 项此前被加载失败遮蔽的 Windows 路径期望，合计 12 项测试代码问题均已修正（未改产品逻辑）；最终 `flutter test test/lite/audio -r expanded --suppress-analytics` → exit 0，`+82: All tests passed!`（16 s）。仅覆盖 `test/lite/audio`，不是全量测试 |
| Rust DSP 模块级单元测试 | **已验证（仅模块级）**：standalone `rustc --test` harness，以及仅含这两个模块的 slice crate `cargo test --lib --offline --target x86_64-pc-windows-gnu`，均 **23 passed / 0 failed**（spatial 11 + crossfeed 12）；接入代码（engine/audio_api）仅做静态审阅（未编译、未链接执行） |
| Rust 完整 crate 编译 / `cargo test` | **本机未运行 `cargo test`；Android CI 编译已通过**：本机工具链缺 MSVC linker，完整 Flick crate 的 `cargo` 未在本机跑通，不能用模块级结果替代；GitHub Actions run #4（head `f3a0b38`）的构建步骤 735 秒成功，完整编译 Rust（见下方 Android 构建行与第 6 节） |
| Flick 补丁顺序应用 | **已验证（补丁检查）**：临时 clean baseline 上 0001 → 0002 顺序 apply 及 reverse check 均 exit 0；`git diff --check` 无空白错误；CI run #4 也确认 0001/0002 应用并还原成功（含新增 `spatial.rs`） |
| Android 构建（GitHub Actions） | **已通过**：run #4（ID `49690434379`）completed / success，`workflow_dispatch`（`feature/android-spatial-audio`，head `f3a0b38`）；总耗时 962 秒（16 分 02 秒），构建步骤 735 秒成功；补丁 0001/0002 应用并还原成功（含新增 `spatial.rs`）。产出未签名 artifact `RMD-12311271-android-arm64-v8a-unsigned`（artifact ID `16952305660`，114,047,750 字节，未签名，不能分发），不是发布 APK。详见 [RELEASE-NOTES.md 第 6 节](./RELEASE-NOTES.md#6-apk-校验信息) |
| 发布 APK 验签与元数据 | **已通过 / 已核对**：`zipalign -c -p 4` 通过、`apksigner verify --print-certs` 通过；v3 签名（`v1=false`、`v2=false`；minSdk 28 支持）；证书 SHA-256 `A6:48:74:20:C1:68:ED:37:7F:D9:1A:F0:14:54:69:9F:09:0D:F6:BB:0B:B7:C8:A3:32:54:58:8D:6C:1B:7C:1D`，DN `CN=Rhine Spatial Audio Personal, O=Hty184, C=CN`，RSA 2048；package `rhine.music.database`、versionCode `12311271`、versionName `0.1231.1271`、minSdk 28、targetSdk 36、仅 `arm64-v8a` |
| 发布 APK 文件名、大小与 SHA-256 | **已登记**：`Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk`；`114,053,678` 字节；SHA-256 `CC85ABC69A88765650431E98961166C0B922B7486DA2D7C6D32D60CFC4566E0E`；发布附件另含 `SHA256SUMS.txt` |
| 真机安装、首次启动与权限/同意门 | **未验证** |
| 空间渲染器四选项、持久化、FX 独立性、Bit-perfect 旁路 | **未验证** |
| 登录、搜索、歌单、歌词、后台/蓝牙/USB DAC 等回归 | **未验证** |
| 覆盖升级/降级/卸载重装 | **未验证**（4.3 仅说明 Android 平台规则） |
| 客观音质测量、盲听、性能/发热/延迟 | **未验证** |

「已做（静态核对）」只说明文档与源码一致性经过比对，不等同于编译通过、测试通过或真机可用。Rust 模块级 23 项通过只覆盖 DSP 两个模块，不代表整个 Flick crate、Flutter 侧或真机通过。Flutter 首轮 69 pass / 11 fail 均为测试代码问题（10 项 pending timer、1 项测试替身缺 getter）；修复后另暴露 1 项被加载失败遮蔽的 Windows 路径期望；合计 12 项测试代码问题已修正，产品逻辑未改，最终 82 项通过。该结果仅覆盖 `test/lite/audio`；`dart analyze` 只对 10 个改动/相关文件 `No issues found!`，目录级仍有 1 条既有 `_engineName` warning；`git diff --check` 通过，未单独运行 `dart format`。Android CI run #4 已完整编译成功（head `f3a0b38`）；发布 APK 已通过 `zipalign -c -p 4` 与 `apksigner verify --print-certs`，并登记大小与 SHA-256（见 [RELEASE-NOTES.md 第 6 节](./RELEASE-NOTES.md#6-apk-校验信息)）。这些构建、自动化与验签结果不能替代全量测试或真机验证。完整范围与未验证项见 [RELEASE-NOTES.md 第 7 节](./RELEASE-NOTES.md#7-验证范围与未验证项)。

---

## 10. 来源与致谢

**感谢上游与参考项目：**

- **Rhine Music Database** 项目及其贡献者：本项目是非官方衍生版本，沿用其 Android 架构与大部分实现，原版权与许可声明保留。
- **[LBEILC / RhineLabUI](https://github.com/LBEILC/RhineLabUI)**：原界面、模型与场景作者。
- **[LyricsX](https://github.com/MxIris-LyricsX-Project/LyricsX)**：歌词获取、解析与显示分层参考。
- **[LyricsKit](https://github.com/MxIris-LyricsX-Project/LyricsKit)**：LRC/YRC/KRC 解析移植；`MusicBridge/lyrics-format.cjs` 单独采用 MPL-2.0，版本与许可随包保留。
- **[Lyrimuse](https://github.com/Yudaotor/lyrimuse)**：统一时间轴、歌词同步与录音版本匹配思路参考。
- **[Flick](https://github.com/moss-apps/Flick)**：行动模式的 Rust/Oboe 音频引擎、USB DAC（UAC2）与 DSP 基础；空间渲染器建立在其音频链路中。
- 以及 NOTICE 所列的 Qt、Flutter、Node.js、字体与其他依赖的作者和许可持有人。

**本说明的核对依据（均为仓库内文件）：**

- `README.md`、`AGENTS.md`、`docs/ANDROID.md`、`docs/audio/service-chain.md`
- `docs/superpowers/specs/2026-12-05-lite-audiolink-design.md`、`docs/flutter-migration/contracts/domain.md`
- `lib/platform/capability_matrix.dart`、`lib/entry/entry_app.dart`、`lib/app/consent_gate.dart`、`lib/hud/modals/settings_modal.dart`
- `lib/lite/pages/lite_settings_page.dart`、`lib/lite/pages/lite_plugins_page.dart`、`lib/lite/audio/pages/lite_audio_settings_page.dart`、`lib/lite/audio/pages/lite_audio_fx_section.dart`
- `lib/lite/audio/lite_audio_models.dart`、`lib/lite/audio/lite_audio_dsp.dart`、`lib/lite/audio/flick/lite_flick_dsp_port.dart`
- `third_party/Flick/rust/src/audio/spatial.rs`、`third_party/Flick/rust/src/audio/crossfeed.rs`、`patches/flick/`（含 `0001-audio-stream-info.patch` 与 `0002-spatial-renderers.patch`）、`android/app/src/main/AndroidManifest.xml`

**AI 辅助声明（沿用上游）：** 本项目在开发过程中广泛使用了 AI 辅助，仍可能存在细微或不易察觉的问题；文档也由 AI 辅助整理。如发现与源码/实际行为不符之处，请通过反馈渠道指出。

---

## 11. 许可证

- 本仓库以 **MIT License** 发布，保留原作者版权声明；见仓库根 `LICENSE`。你可以在遵守 MIT 条款（保留版权与许可声明）的前提下使用、复制、修改、分发。软件按「现状」提供，不附带任何明示或默示担保。
- 第三方字体、Qt、Flutter、Node.js、Three.js、MiSans、Novecento、Flick 及其他依赖遵循各自许可证；相关许可随 Android 分发包保留，详见 `NOTICE` 与各组件许可文件。`MusicBridge/lyrics-format.cjs` 单独采用 MPL-2.0。
- **插件与音乐内容**：第三方插件、平台接口、音频/图片/MV 内容各自受其许可证、服务条款与版权约束；本项目的 MIT 许可不覆盖它们，也不授予任何音乐下载、再分发或绕过付费的权利。
- **空间渲染器**：本版新增的自研参数化实现随仓库代码适用 MIT；未引入 Apple/Sony 的任何专有代码、数据或商标素材。MIT 不授予使用 Apple、Sony 或其他权利人商标、商号或宣称官方关联的权利。
- 本项目为非官方衍生作品；《明日方舟》、「莱茵生命」等名称、标志与视觉设计的权利归各自权利人所有，MIT 许可不代替第三方内容的授权。

---

## 12. 源码与构建方式

- **本版源码（Tag）：** <https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/v0.1231.1271-spatial.1>（Tag 在文档提交后创建）
- **本版源码（分支）：** <https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/feature/android-spatial-audio>
  - 本版分支：`feature/android-spatial-audio`；构建提交：`f3a0b38`；上游基线：`1d6c198`
  - 本版 tag：`v0.1231.1271-spatial.1`
  - **Tag 与构建提交的关系：** Tag 指向的最终提交在构建提交 `f3a0b38` 之上仅追加文档（`README-zh.md`、`RELEASE-NOTES.md`、`README.md`）；APK 由 `f3a0b38` 的 Actions run 构建，Tag 指向的文档提交不是 CI head。
- **上游源码：** <https://github.com/Rhine-Music-Database/Rhine-Music-Database-Flutter>
- **本版发布页与下载（Tag）：** <https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1271-spatial.1>
- **全部发布：** <https://github.com/Hty184/Rhine-Music-Database-Flutter/releases>
- **反馈渠道：** [本版 GitHub Issues](https://github.com/Hty184/Rhine-Music-Database-Flutter/issues)
  - 上游通用问题：<https://github.com/Rhine-Music-Database/Rhine-Music-Database-Flutter/issues>（本版空间渲染器、签名与安装问题请发到本版 Issues）

**构建提示（详见 [RELEASE-NOTES.md](./RELEASE-NOTES.md#8-源码与构建方式) 与 `docs/ANDROID.md`）：**

- 环境：Flutter/Dart（按 `pubspec.lock`）、Qt 6.12.0 Android kit、Android SDK/NDK、JDK 21、Node.js、Python 3、CMake/Ninja 等；克隆/检出后先初始化子模块：`git submodule update --init --depth 1 third_party/qt` 与 `git submodule update --init --depth 1 third_party/Flick`；本机构建前再运行 `npm run build:qt:android -- --check`。
- 正式命令：`npm run build:flutter:android`（debug 加 `-- --debug`）。不要用裸 `flutter build apk` 发布。
- Flick 是子模块，本版改动通过 `patches/flick/` 下的补丁在构建时自动应用/还原，构建入口会处理，请勿手动保持 Flick 子模块处于修改状态。构建完成后源码应恢复干净。
- **本版本地构建提示：** 若本地 `third_party/Flick` 目录下没有 `.git`（例如从压缩包/tarball 解压而来），补丁脚本会把它当成「未初始化」并**跳过 0001/0002 两个补丁且不报错**，此时该次本地构建的 APK 不会包含空间渲染器。本地构建前必须按上一条初始化 Flick 子模块（基线 `c6cb115`），或手动应用并核对 `spatial.rs` 已进入构建。**GitHub Actions 不受此影响**：`.github/workflows/flutter.yaml` 在 checkout 后显式执行 `git submodule update --init --depth 1 third_party/Flick`（第 51–54 行），CI 的 Flick 带 `.git`，构建脚本会按 0001 → 0002 应用补丁。详见 [RELEASE-NOTES.md 第 8 节](./RELEASE-NOTES.md#8-源码与构建方式)。
- 构建产物路径：`build/app/outputs/flutter-apk/app-arm64-v8a-release.apk`。**该路径只是本地构建产物；最终发布 APK 的文件名、大小、SHA-256 与签名证书指纹以发布页/RELEASE-NOTES 为准。**
- 签名密钥、口令、keystore 不入库；本版最终 APK 的个人 release 签名不在 GitHub Actions 中完成，CI 只产出未签名构建产物（CI 的构建会应用 Flick 补丁并编译空间渲染器，但该 artifact 未签名）。

---

*本说明依据 2026-12-16 的源码、验证记录与发布信息整理。APK 文件名、大小、SHA-256 与 CI 结果以 [RELEASE-NOTES.md 第 6 节](./RELEASE-NOTES.md#6-apk-校验信息) 和发布页附件为准；若本说明与源码或实际产物不一致，以源码与发布产物为准，并请通过 [Issues](https://github.com/Hty184/Rhine-Music-Database-Flutter/issues) 告知。*
