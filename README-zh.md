# RHINE MUSIC DATABASE · Android 中文说明

**当前版本：0.1231.1272 空间音频 v2** · 文档日期：2026-12-16

RHINE MUSIC DATABASE 是一个非官方的《明日方舟》「莱茵生命：访问」风格音乐终端。Android 版由 Flutter 入口、Flutter LiteMode（行动模式）与同进程 Qt FullMode（驻派模式）组成。当前 v2 在 Lite 空间渲染器基础上，加入 **XM5 空间助手、FullMode 空间渲染器与 FFmpeg 解码构建链，以及 Android HUD 绘制/上传优化**。

> **正式发布以 [v0.1231.1272 Release](https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1272) 为准。** 发布 APK 附件、`SHA256SUMS`、签名说明、构建证据与验收结果均在该 Release 公布；本文记录源码功能与验证边界，不另硬编码随构建变化的 run 编号、附件大小、摘要或证书指纹。不要把 CI 未签名 artifact 当作发布安装包。

---

## 1. 当前版本与发布状态

| 项目 | 内容 |
| --- | --- |
| 应用 / 包名 | RHINE MUSIC DATABASE / `rhine.music.database` |
| versionName / versionCode | `0.1231.1272` / `12311272`（`pubspec.yaml`：`0.1231.1272+12311272`） |
| 分支 / HUD 代码基线 | `feature/fullmode-spatial-xm5` / `90f60d7` |
| Release tag | [`v0.1231.1272`](https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1272) |
| 系统与架构 | Android 9（API 28）及以上，仅 `arm64-v8a`；需 OpenGL ES 3.0 |
| 发布附件与 SHA-256 | 以 Release 的 APK 附件与 `SHA256SUMS` 为准 |
| 签名、构建与验收 | 以 Release 的签名说明、构建证据与验收结果为准 |

**安装与升级不要提前套用 v1 结论。** v1 发布 APK 的旧版签名证书 SHA-256 为：

```text
A6:48:74:20:C1:68:ED:37:7F:D9:1A:F0:14:54:69:9F:09:0D:F6:BB:0B:B7:C8:A3:32:54:58:8D:6C:1B:7C:1D
```

该指纹只证明 **v1 已发布 APK** 的历史验签结果，不自动适用于当前版本。当前版本的签名证书、覆盖升级条件与安装步骤以 Release 的签名说明为准；核对前不应假设仍由同一证书签名或可以直接覆盖升级。卸载同包名应用会清除登录凭据、插件、设置、队列、历史与缓存；操作前请自行备份必要信息。

**非官方声明：** 本项目与 Apple、Sony、鹰角网络等无隶属、合作或背书关系。「Apple 风格」「Sony 风格」仅描述风格化模拟的调音倾向，不是厂商官方渲染器或算法，不含厂商闭源空间音频数据。

---

## 2. Android 功能边界

- 可用音乐来源为 **5 个**：塞壬唱片（内置）与网易云音乐、QQ 音乐、酷狗音乐、波点音乐（插件市场插件）。具体能力取决于插件、账号、版权与网络。
- **本地音乐扫描与「官方客户端」入口在 Android 不可用**；不提供音乐下载或离线曲库。
- Lite（行动模式）使用 Flutter 界面与 Flick Rust/Oboe 音频链路，支持高级音频设置、USB DAC（UAC2）及软件 DSP。
- FullMode（驻派模式）由独立 Qt Activity 承担界面、3D 资料库、播放、插件和设置；不是 Flutter PlatformView 混合业务页面。
- 两种模式均提供播放队列、后台播放、通知栏/锁屏媒体控制及耳机按键处理；具体平台能力以实际设备为准。
- 插件通过插件市场安装、启用、更新、回滚或卸载；当前 Android 未接入「从文件导入插件」。

---

## 3. XM5 空间助手（v2 新增）

当前源码已完整整合 [Hty184/xm5-spatial-assistant](https://github.com/Hty184/xm5-spatial-assistant) **v0.4.4**，不是仅添加外部跳转或入口壳：

- **15 个 Java 源文件**：`android/app/src/main/java/com/xm5/spatial/`；
- **AIDL 接口**：`android/app/src/main/aidl/com/xm5/spatial/IXm5ShizukuService.aidl`；
- **配套资源**：`xm5_colors.xml`、`xm5_styles.xml` 与 `xm5_ic_launcher.xml`；
- 使用 **Shizuku API / provider 13.1.5**，提供普通接口检测、Shizuku 系统控制、音频链路诊断、头部姿态与方向诊断等原有能力。

### 3.1 两个应用内入口

- **Lite：** 底部导航「设置」→「XM5 空间助手」。
- **FullMode：**「设置」→「音频」→「XM5 空间助手」→「打开」。

两个入口都打开同一个 `com.xm5.spatial.MainActivity`。该 Activity **不导出、没有 LAUNCHER**，只供 Rhine 内部启动；FullMode 通过 JNI 调用，Lite 通过 `rhine.music.database/xm5_assistant` MethodChannel 调用。

### 3.2 权限、身份与进程

- privileged 操作由 **Shizuku UserService** 执行，进程后缀为 **`:xm5_audio`**。
- 仅支持 Shizuku 的 **ADB shell（UID 2000）** 或 **Root（UID 0）** 身份；其他身份不会执行系统控制。应用本身不调用 `su`。
- Android 12（API 31）及以上读取蓝牙耳机产品名需要运行时权限 **`BLUETOOTH_CONNECT`**。拒绝后设备名称可能不可见，不应影响普通播放。
- 系统 Spatializer 控制需要 **Android 13（API 33）及以上**；较低版本仍可进行基础检测。实际耳机、ROM 与输出路由能力决定了功能是否可用。
- Shizuku 需要另行安装、启动并授权；手机重启后通常需重新启动 Shizuku。Root 模式下的系统操作以 Root 权限执行，请先理解相应风险。

> XM5 空间助手操作的是 Android/兼容索尼耳机的系统空间音频能力；它与 Rhine 播放器内的 Lite/FullMode 软件空间渲染器是不同链路，不应混为一谈。XM5 与 Shizuku 的 MIT 声明见 [NOTICE](./NOTICE)。

---

## 4. 空间渲染器

### 4.1 FullMode（v2 设置与解码接入）

入口：**FullMode「设置」→「音频」→「空间渲染器」**。四档为：

| 选项 | 含义 |
| --- | --- |
| **Off / 关闭** | 不启用该空间渲染处理 |
| **Apple / Apple 风格** | 干净、凝聚的风格化模拟 |
| **Sony / Sony 风格** | 宽广、厚实的风格化模拟 |
| **Studio / Studio 中性** | 偏中性、少染色的风格化模拟 |

这些是**风格化 HRTF 模拟**，不是 Apple 或 Sony 官方渲染器，也不使用厂商闭源数据。

FullMode 当前解码后端需要 Qt **FFmpeg** 插件提供 PCM，才能启用该渲染路径。Android 源码构建链已接入 `qt-ffmpeg`：从锁定源码构建 **FFmpeg 9.0.2**，Qt kit 纳入 `libavcodec.so`、`libavformat.so`、`libavutil.so`、`libswresample.so`、`libswscale.so` 五个共享库与 `ffmpegmediaplugin`，TLS 复用项目静态 OpenSSL。构建配置未启用 GPL、version3 或 nonfree，FFmpeg 采用 **LGPL-2.1-or-later**；对应源码、构建方式与许可文本见 [NOTICE](./NOTICE) 和 [docs/ANDROID.md](./docs/ANDROID.md)。

脚本会检查 Qt kit 的插件与五库是否齐全；发布 APK 的 CI、插件、`libs.xml` 与库清单验收结果以 Release 的构建证据为准。源码集成和设置项存在不等同于真机功能已经验证，本次未验证空间听感及 HLS/PCM 播放链路。

### 4.2 Lite（沿用 v1 能力）

入口：**Lite「设置」→「高级音频设置」→「FX」→「空间渲染器」**，同样提供 Off / Apple 风格 / Sony 风格 / Studio 中性。

- 该处理属于软件 DSP，不是 bit-perfect；Bit-perfect / 原始流模式会旁路软件 DSP，包括空间渲染器。
- 空间渲染器选项与「启用 FX」开关独立；停用空间处理需将选项切回 Off。
- 实际 DSP 需要已有播放音频会话；平台、输出设备和设置仍可能影响结果。
- v2 的 FullMode 设置项不表示 Lite 与 FullMode 共用同一解码后端；两者链路不同。

---

## 5. Android HUD 代码优化（90f60d7）

`90f60d7` 已加入以下 **FullMode/Qt HUD 代码路径优化**：

1. **命令流脏区**：按公共前缀/后缀定位变化区域；无法安全定位时回退整块重画。
2. **静态 / 动态分层**：满足合成与作用域边界条件时拆成两层纹理，静态层不变时仅更新动态层；不满足条件时回退单层。
3. **按子区域绘制与纹理上传**：HUD 自管纹理以脏矩形裁剪重画和上传，避免把所有局部变化都视为整图更新。
4. **文字及绘制命令相交预筛**：对整体落在裁剪区外的命令提前跳过；旋转等不安全作用域不强行预筛。
5. **性能账本字段**：记录 `hudPaints`、`hudDirtyPercent`、`hudCullPercent`、`hudUploads`、`hudUploadBytes`、`hudUploadPercent`，用于观察重画、预筛与上传范围。

这里只说明代码实现与可观测字段，**不声明帧率提升、功耗下降或具体收益百分比**。本次未进行小米 15 真机安装、滑动/转场、HUD 正确性、帧率、延迟、发热与功耗验证。历史 CI run #6 不包含这批性能改动，不能用其构建成功替代真机性能结论。

---

## 6. 构建、产物与验证边界

### 6.1 run #6 历史构建检查点

| 字段 | 已记录值 |
| --- | --- |
| Workflow run | **#6**，ID `49701793320` |
| 链接 | <https://github.com/Hty184/Rhine-Music-Database-Flutter/actions/runs/49701793320> |
| 构建提交 | `e3e06b6` |
| 状态 / 耗时 | 完整 Android 构建 `success` / **16m47s** |
| Artifact | `RMD-12311272-android-arm64-v8a-unsigned.zip` |
| Artifact ID / 大小 | `16956137458` / **114,138,214 B** |
| Artifact digest | `335e0747e07733c61e3a195088446442c5957ee03fbdcf4319b2e38c66f3b1f0` |

该 artifact 是 **CI 未签名 ZIP**，不是发布 APK；其提交 `e3e06b6` 早于 HUD 基线 `90f60d7`，**不含后续 perf/HUD 改动，也不含后来接入的 FFmpeg 源码构建链**。ZIP 大小/digest 仅属于这个历史检查点，不能当作发布 APK 大小/SHA-256，也不能据此宣称可安装、可升级或证书已核验。发布构建证据、APK 与校验信息以 Release 为准。

对该检查点 APK 的静态检查确认：包名 `rhine.music.database`，versionName/versionCode 为 `0.1231.1272` / `12311272`，minSdk 28、targetSdk 36、仅 `arm64-v8a`；包含 35 个 XM5 类、Shizuku Provider、相关权限与 V3 元数据，APK 未签名，且 FFmpeg 确实缺失。**这些只是静态产物事实，不代表安装、功能或真机验证通过。**

### 6.2 自动化与真机状态

- **5 个改动 Dart 文件**已执行 `dart analyze`，**无问题**；这是指定文件静态检查，不等于全仓无问题。
- `90f60d7` 全量 Flutter 测试为 **+3924 / -106，仍未通过**，不得表述为全部通过。
- 对相同 **29 个失败文件**串行对照：当前为 **+882 / -95**，`9443bb1` 基线为 **+883 / -94**；共同失败 **94** 项，仅当前失败 **1** 项，仅基线失败 **0** 项。
- 仅当前失败为 `test/basic/basic_art_cache_worker_test.dart:800` 的 prefetch 重试断言：**Expected `<1>` / Actual `<0>`**。相关实现和测试在两版本间无差异；当前分支独立使用 `--plain-name` 连续运行 3 次均通过，因此记为**疑似时序波动，未证实为稳定新增回归**，不据此撤销全量未通过结论。
- 上述 Flutter 结果来自已记录的分支/基线对照；本次未重新运行完整 Rust 测试，Qt/FFmpeg/Android 构建以正式 Release 关联的 CI 记录为准，也不把旧版测试结果继承为 v2 通过结论。
- **本次未验证：**小米 15 真机安装、XM5/Shizuku、两种模式空间渲染与听感、后台播放、HUD 正确性及性能。
- 发布 APK 的 Qt FFmpeg 插件、五库与 `libs.xml` 静态清单核验结果见 Release；**本次未在真机验证** HTTPS/HLS 输入、FFmpeg 后端 PCM 解码和空间渲染联动。

---

## 7. 源码构建

正式 Android 构建统一使用：

```sh
npm run build:flutter:android
```

debug 构建使用 `npm run build:flutter:android -- --debug`。不要用裸 `flutter build apk` 作为发布路径，否则会跳过 Qt staging、资源和版本码编排。环境与子模块要求见 [docs/ANDROID.md](./docs/ANDROID.md)；Node 依赖使用 `npm ci`，Dart/Flutter 依赖以 `pubspec.lock` 为准。

Flick 以 `third_party/Flick` 子模块保留，上游源码在构建时应用：

- `patches/flick/0001-audio-stream-info.patch`：补充音源位深/码率等信息；
- `patches/flick/0002-spatial-renderers.patch`：加入风格化空间渲染器及对应控制。

FFmpeg 9.0.2 由 `scripts/build-ffmpeg-android.cjs` 按 `vendor/ffmpeg/source.json` 的版本和 SHA-256 锁下载、校验并交叉编译，完整 Qt/Android 构建会自动准备 OpenSSL、FFmpeg 与 Qt kit。具体环境、缓存和部署检查见 [docs/ANDROID.md](./docs/ANDROID.md)。

因此 NOTICE 已明确记录 **Flick 存在构建时补丁修改**，不再使用「未修改上游源码」的旧表述。XM5、Shizuku、Flick 及其他组件遵循各自许可证；FFmpeg 按当前构建配置采用 LGPL-2.1-or-later，未启用 GPL、version3 或 nonfree，对应源码获取、重建方式与许可证文本见 [NOTICE](./NOTICE)。

---

## 8. v1 历史与当前版本的区别

v1（`0.1231.1271+12311271`，tag `v0.1231.1271-spatial.1`，分支 `feature/android-spatial-audio`，构建提交 `f3a0b38`）的历史记录保留在 [RELEASE-NOTES.md](./RELEASE-NOTES.md)。它发布的是 **Lite 空间渲染器**，已有独立签名 APK、SHA-256、CI run #4 和局部测试记录。

v2 当前新增 **XM5 空间助手、FullMode 空间渲染器、FFmpeg 源码构建链与 HUD 优化**，并改用 `0.1231.1272+12311272`、`feature/fullmode-spatial-xm5` 和 tag `v0.1231.1272`。v1 的 APK 校验值、签名证书、局部 82 项 Flutter 测试与 23 项 Rust 模块测试均属于历史版本，**不能自动继承为 v2 的发布产物或全量验证结论**。

反馈请提交至 [本分支维护仓库 Issues](https://github.com/Hty184/Rhine-Music-Database-Flutter/issues)，并附版本、设备、Android 版本、模式、复现步骤与日志；不要提交账号、验证码、Cookie、签名密钥或其他敏感信息。
