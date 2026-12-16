# RHINE MUSIC DATABASE · Android 发布记录

## 当前：0.1231.1272 空间音频 v2

**Tag：** [`v0.1231.1272`](https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1272) · **分支：** `feature/fullmode-spatial-xm5` · **HUD 代码基线：** `90f60d7` · **version：** `0.1231.1272+12311272`

当前版本完整整合 XM5 空间助手 v0.4.4，加入 FullMode 空间渲染器、FFmpeg 9.0.2 源码构建链与 Android HUD 代码优化。发布 APK 附件、`SHA256SUMS`、签名说明、构建证据与验收结果以 [v0.1231.1272 Release](https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1272) 为准；仓库文档不另硬编码随构建变化的 run 编号、附件大小、摘要或证书指纹。

### v2.1 本次变化

#### 完整集成 XM5 空间助手

- 上游：[Hty184/xm5-spatial-assistant v0.4.4](https://github.com/Hty184/xm5-spatial-assistant)。
- 集成内容包括 `android/app/src/main/java/com/xm5/spatial/` 下 **15 个 Java 文件**、`IXm5ShizukuService.aidl` 及颜色/样式/图标资源，不是外部 App 跳转壳。
- 使用 **Shizuku API / provider 13.1.5**；privileged 操作由进程后缀 **`:xm5_audio`** 的 UserService 执行，仅支持 **ADB shell UID 2000 / Root UID 0**。
- `com.xm5.spatial.MainActivity` 为 Rhine **内部不导出 Activity**，无独立 LAUNCHER。Lite 入口为「设置 → XM5 空间助手」；FullMode 入口为「设置 → 音频 → XM5 空间助手」。
- Android 12（API 31）及以上读取蓝牙耳机名称需 **`BLUETOOTH_CONNECT`** 运行时权限；拒绝时名称可能不可见，但不应影响播放。系统 Spatializer 控制需要 Android 13（API 33）及以上，基础检测仍受设备/ROM 能力限制。
- XM5/Shizuku 的 MIT 许可已补入 `NOTICE`；XM5 系统空间音频控制与 Rhine 软件空间渲染器是不同链路。

#### FullMode 空间渲染器与 FFmpeg

- 入口：**FullMode「设置 → 音频 → 空间渲染器」**。
- 选项：**Off / Apple / Sony / Studio**（界面中文为关闭、Apple 风格、Sony 风格、Studio 中性）。
- 它们是**风格化 HRTF 模拟**，不是 Apple/Sony 官方渲染器或算法，不含厂商闭源空间音频数据。
- 当前 Android 解码后端需要 Qt **FFmpeg** 插件提供 PCM。源码构建链已接入 `qt-ffmpeg`：FFmpeg **9.0.2** 从锁定发布包下载并校验 SHA-256，构建 `libavcodec.so`、`libavformat.so`、`libavutil.so`、`libswresample.so`、`libswscale.so` 五个共享库，Qt kit 同时纳入 `ffmpegmediaplugin`。
- TLS 复用项目的静态 OpenSSL；FFmpeg 使用 `--enable-shared --disable-static`，并明确禁用 GPL、version3 与 nonfree，按 **LGPL-2.1-or-later** 记录许可、对应源码与重建方式。详见 `NOTICE`、`vendor/ffmpeg/source.json` 和 `docs/ANDROID.md`。
- 构建脚本会检查 Qt kit 的插件与五库；发布 APK 的 CI、插件、`libs.xml` 和库清单验收结果见 Release。源码集成不代表真机验证，本次未验证空间听感、HLS 输入与 PCM 解码/渲染链路。

#### Android HUD 优化（90f60d7）

- 命令流按公共前缀/后缀计算**脏区**，无法安全定位时回退整块重画。
- 支持**静态/动态分层**；满足合成边界时静态层不变可仅更新动态层，否则回退单层。
- 自管 HUD 纹理按脏矩形进行**子区域绘制与上传**。
- 对裁剪区外文字/绘制命令做**相交预筛**，旋转等不安全作用域不强行预筛。
- 新增账本字段：`hudPaints`、`hudDirtyPercent`、`hudCullPercent`、`hudUploads`、`hudUploadBytes`、`hudUploadPercent`。

以上仅是代码路径和观测字段说明，**没有已核验的帧率、功耗或收益百分比**。本次未验证小米 15 真机的 HUD 正确性、滑动/转场、帧率、延迟、发热与功耗。

### v2.2 run #6 历史构建检查点

| 字段 | 值 |
| --- | --- |
| Workflow run | **#6** / ID `49701793320` |
| Run 链接 | <https://github.com/Hty184/Rhine-Music-Database-Flutter/actions/runs/49701793320> |
| Head | `e3e06b6` |
| 结果 / 耗时 | 完整 Android 构建 `success` / **16m47s** |
| Artifact ID | `16956137458` |
| Artifact 文件名 | `RMD-12311272-android-arm64-v8a-unsigned.zip` |
| Artifact 大小 | **114138214 B** |
| Artifact digest | `335e0747e07733c61e3a195088446442c5957ee03fbdcf4319b2e38c66f3b1f0` |

该 ZIP 是 CI **未签名 artifact**，不是发布 APK：其 head `e3e06b6` 不包含 `90f60d7` 的后续 HUD/perf 改动，也不包含后来接入的 FFmpeg 源码构建链。artifact 的大小/digest 仅属于该历史检查点，不得写成发布 APK 大小/SHA-256，也不得据此宣称可安装、可覆盖升级或签名已核验。发布构建证据与附件校验信息以 Release 为准。

检查点 APK 的静态检查还确认了包名 `rhine.music.database`、versionName/versionCode `0.1231.1272` / `12311272`、minSdk 28、targetSdk 36、`arm64-v8a`，以及 35 个 XM5 类、Shizuku Provider、相关权限和 V3 元数据；APK 未签名，FFmpeg 确实缺失。此结果仅描述静态内容，**不构成安装、功能或真机通过结论**。

### v2.3 正式 Release、安装与签名

正式发布页：<https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1272>。

- APK 附件及文件名、大小和 SHA-256 以该 Release 的附件与 `SHA256SUMS` 为准。
- 签名方案、证书摘要、验签结果、安装与覆盖升级条件以 Release 的签名说明为准。
- CI 构建证据以及 Qt FFmpeg 插件、五库、`libs.xml` 和发布包清单的验收结果以 Release 为准。本文所述“源码构建链已接入”不替代发布 APK 验收。
- 安装前应核对 Release 附件与 `SHA256SUMS`，不要使用名称含 `unsigned` 的 CI artifact。

v1 已发布 APK 的旧版证书 SHA-256 为
`A6:48:74:20:C1:68:ED:37:7F:D9:1A:F0:14:54:69:9F:09:0D:F6:BB:0B:B7:C8:A3:32:54:58:8D:6C:1B:7C:1D`。
它只属于下方 v1 历史记录，**不得据此宣称当前版本仍由同一证书签名**。当前版本的证书与覆盖升级条件以 Release 签名说明为准；签名不同会受 Android 签名规则限制。卸载同包名应用会清除登录凭据、插件、设置、队列、历史与缓存，操作前应备份必要信息。

### v2.4 验证范围

- **5 个改动 Dart 文件**已执行 `dart analyze`，**无问题**；这是指定文件静态检查，不是全仓静态检查结论。
- `90f60d7` 全量 Flutter 结果为 **+3924 / -106，全量仍未通过**，不可写成全部通过。
- 相同 **29 个失败文件**的串行对照结果为：当前 **+882 / -95**，`9443bb1` 基线 **+883 / -94**；共同失败 **94** 项，仅当前失败 **1** 项，仅基线失败 **0** 项。
- 仅当前失败是 `test/basic/basic_art_cache_worker_test.dart:800` 的 prefetch 重试断言，**Expected `<1>` / Actual `<0>`**。相关实现与测试在两版本间无差异，当前分支独立使用 `--plain-name` 连续运行 3 次均通过，故记为**疑似时序波动，未证实为稳定新增回归**；这不改变全量未通过状态。
- 上述 Flutter 结果来自已记录的分支/基线对照；本次未重新运行完整 Rust 测试，Qt/FFmpeg/Android 构建以正式 Release 关联的 CI 记录为准。v1 的局部 82 项 Flutter 测试与 23 项 Rust 模块测试仅保留为历史，不继承为 v2 全量通过结论。
- 已知 run #6 只证明 `e3e06b6` 的完整 Android 构建成功，不能证明当前 HEAD、FFmpeg、签名包或真机行为。
- **本次未验证：**小米 15 真机、XM5/Shizuku、Lite/FullMode 空间渲染与听感、后台播放、HUD 正确性和性能，以及安装/覆盖升级。
- 发布 APK 的 FFmpeg 插件、五库与 `libs.xml` 静态清单核验结果见 Release；**本次未在真机验证** HTTPS/HLS 输入、PCM 解码和空间渲染联动。

---

## 历史：0.1231.1271 空间音频 v1 — Lite 可替换 Apple/Sony 风格空间渲染器

**Tag：** `v0.1231.1271-spatial.1` · **发布日期：** 2026-12-16 · **分支：** `feature/android-spatial-audio` · **构建提交：** `f3a0b38`（上游基线 `1d6c198`）

本版为 Android 9 及以上、仅 `arm64-v8a` 的 Rhine 音乐终端加入**行动模式可替换空间渲染器**。它是维护者**个人 release 签名**的独立构建，与官方包签名不同；如已装同包名旧版，请先卸载再安装。以下全部构建、签名、测试和安装结论仅属于 v1，不适用于上方当前 v2。

> 安装前请先阅读第 2 节，并核对第 6 节的 APK 校验信息。本版尚未做真机验证，完整范围见第 7 节。

---

### v1.1 发布信息

| 字段 | 值 |
| --- | --- |
| 显示版本名 | **0.1231.1271 空间音频版** |
| versionName / versionCode | `0.1231.1271` / `12311271`（来自 `pubspec.yaml` 的 `0.1231.1271+12311271`） |
| 包名 | `rhine.music.database` |
| Release tag | `v0.1231.1271-spatial.1` |
| 源码仓库（Fork，Tag） | <https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/v0.1231.1271-spatial.1>（分支链接见第 8 节） |
| 源码仓库（分支） | <https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/feature/android-spatial-audio> |
| 源码分支 / 构建提交 | `feature/android-spatial-audio` / `f3a0b38`（上游基线 `1d6c198`） |
| 发布页 | <https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1271-spatial.1> |
| 系统 / 架构 | Android 9（API 28）及以上；仅 `arm64-v8a`；OpenGL ES 3.0 |
| APK 签名 | 维护者**个人 release 签名**（不是 debug 签名，不是 CI 未签名产物） |
| APK 附件 | `Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk` |
| APK 大小 / SHA-256 | 114,053,678 字节 / `CC85ABC69A88765650431E98961166C0B922B7486DA2D7C6D32D60CFC4566E0E`（详见第 6 节） |
| 校验信息 | 见第 6 节 |
| 构建 / CI run | [#4 completed / success](https://github.com/Hty184/Rhine-Music-Database-Flutter/actions/runs/49690434379) · 962 秒 · head `f3a0b38` |
| 反馈渠道 | [GitHub Issues](https://github.com/Hty184/Rhine-Music-Database-Flutter/issues) |

> **Tag 与构建提交的关系：** Tag `v0.1231.1271-spatial.1` 指向的最终提交在构建提交 `f3a0b38` 之上仅追加文档（`README-zh.md`、`RELEASE-NOTES.md`、`README.md`）；APK 由 `f3a0b38` 的 Actions run 构建，Tag 指向的文档提交不是 CI head。

---

### v1.2 安装前必读

1. **先卸载同包名旧版，再安装本版（会清数据）。**
   本版 APK 使用维护者**个人 release 签名密钥**，与官方包的签名不同。如果手机里已有包名同为 `rhine.music.database` 的官方版或旧版，直接覆盖会因「签名不一致 / 应用未安装」失败。请先确认自己记得各平台登录方式、备份必要信息，再**卸载旧版 → 安装本版**。卸载会清除登录凭据、已安装插件、设置（含空间渲染器与音频参数）、队列/历史与缓存；应用设置了 `allowBackup=false`，不会从系统云备份自动恢复。已保存到系统相册的封面图不受影响。
2. **不要使用 GitHub Actions 的未签名 artifact 安装。**
   本次 CI 产物是未签名构建产物（artifact `RMD-12311271-android-arm64-v8a-unsigned`，artifact ID `16952305660`，114,047,750 字节，未签名，名称含 `unsigned`），不是本版可安装 APK，不能拿来安装、覆盖旧版或分发。本版发布 APK 由维护者在本地用个人 release 密钥签名；密钥、口令与 keystore **不会**进入仓库、CI、文档或聊天记录。请只从本页所在发布页下载附件。
3. **核对校验值后再安装。**
   用第 6 节的方法计算 SHA-256，与第 6 节登记值逐字比对；不一致时不要安装，删除文件后重新下载并反馈。
4. **系统要求：** Android 9（API 28）及以上、`arm64-v8a`、支持 OpenGL ES 3.0。没有 32 位或 x86_64 版本；不满足系统/架构条件的设备可能无法安装。当前 Flutter 宿主清单未声明安装期 GLES 过滤，支持 OpenGL ES 3.0 是文档列出的系统要求。
5. **功能边界：** Android 版音源为塞壬唱片（内置）与网易云音乐、QQ 音乐、酷狗音乐、波点音乐（市场插件）。**本地音乐与「官方客户端」入口在 Android 不可用**；不提供音乐下载/离线曲库。详见 [README-zh.md](./README-zh.md)。
6. **非官方声明：** 本项目为非官方衍生作品，与 Apple、Sony、鹰角网络等无隶属、合作或认可关系。本版空间渲染器是**自研风格化参数 HRTF 模拟**，不是 Apple 或 Sony 的官方渲染器/算法，不含其闭源数据。详见第 5 节。
7. **本版仅改变行动模式的音频渲染，不改变内容来源与账号规则。** 音乐/评论/MV 的可用性取决于平台账号、版权、插件与网络；应用不提供下载或绕过付费功能。

**建议安装顺序：** 发布页下载 APK → 按第 6 节方法比对文件名、大小与 SHA-256 → 如有同包名官方版或旧版，备份信息后卸载 → 安装本版 → 启动并按 README 第 5 节完成同意门/模式选择 → 选择「行动模式」→ 设置 → 高级音频设置 → FX → 空间渲染器。

---

### v1.3 本次新增

- **新增可替换的空间渲染器（仅行动模式）**：在「设置 → 高级音频设置 → FX → 空间渲染器」提供四档：**Off / Apple 风格 / Sony 风格 / Studio 中性**；默认 Off，选择即时生效并持久化，重启保留。
- **可选的风格化听感**：
  - **Apple 风格**：清晰聚焦、通透明亮，适中声场（30° 虚拟扬声器取向、2 条短反射、presence 提升）；
  - **Sony 风格**：宽广厚实、氛围感强，低频更饱满（44° 最长 ITD 取向、4 条更响更长的反射、低频架提升）；
  - **Studio 中性**：中性克制、轻微声场，音染最小（18° 取向、2 条轻微反射）；
  - **Off**：关闭，保持原始立体声。
  以上为调音取向描述；详细声明、实现概要和未验证项见第 5 节。
- **与既有音频开关的配合**：空间渲染器独立于「启用 FX」开关——关闭「启用 FX」不影响已选的空间渲染器；开启后 payload 的 `enabled`/`requiresSession` 为 true，实际 DSP 只在已有播放会话时应用，否则等待音频会话。切回 Off 后不再做空间处理；仅就空间渲染器而言，不再置 `enabled`/`requiresSession`（其他 DSP 仍按其设置决定）。
- **Bit-perfect/原始流旁路**：Bit-perfect 或原始流模式仍旁路全部软件 DSP（包括空间渲染器）。`applyDsp` 返回的 `LiteDspStatus.skipped` 会记录整套 DSP 的通用旁路原因「Bit-perfect/原始流模式会旁路软件 DSP，以保证数据逐位输出」；若所选渲染器不是 Off，再追加「空间渲染器（Apple 风格）已跳过：Bit-perfect/原始流模式旁路软件 DSP」（括号内为所选风格名）。这些 `skipped` 条目不在正常页面展示（见 5.2）。此时传给 Flick 的 crossfeed 级别为 0、`applied` 为空；所选为 Off 时没有空间渲染器专属的 applied/skipped 条目，但通用旁路 skipped 仍在。FX 卡片底部写明「Bit-perfect / 原始流模式会旁路空间渲染器，以保证逐位输出。」**未启用 Bit-perfect/原始流模式时**，开启空间渲染器则不再处于逐位直通状态；启用该模式时即使选了风格也会被整体旁路。
- **Rust 侧实现**：在 Flick 音频引擎中新增自研参数化双耳渲染（虚拟扬声器、Woodworth ITD 球头近似、双极点头影低通、RBJ 耳廓滤波、最多 4 条早期反射、低频管理、干湿混合、软限幅），复用现有 `audio_set_crossfeed` 级别 4–6；保留 0–3 旧 BS2B 档位兼容，未新增 FFI 或第三方依赖。实时 `process` 不分配内存，非立体声缓冲不改动；新状态分配仅限初始化/采样率变更。
- **测试代码**：Flutter 侧为模型序列化与旧配置迁移、DSP payload/会话逻辑、Flick 端口传参、FX 页展示与设置页持久化补充了测试；Rust 侧 `spatial.rs` 新增 11 项、`crossfeed.rs` 新增 5 项单元测试（覆盖静音/限幅/左右对称/ITD/风格宽度与低频差异/采样率重绑定/幂等/非立体声绕过等）。Rust 模块级测试结果为 **23 passed / 0 failed**（standalone `rustc --test` 与 slice crate，仅模块级；spatial 11 + crossfeed 12）；Flutter 本次 `test/lite/audio` 82 项测试于 2026-12-16 复跑通过（exit 0，`+82: All tests passed!`，16 s）。Flutter 首轮 69 pass / 11 fail（10 项 pending timer、1 项测试替身缺 getter）；修复后另暴露 1 项此前被加载失败遮蔽的 Windows 路径期望，合计 12 项测试代码问题均已修正（产品逻辑未改），最终 82 项通过。本机未跑通完整 Flick crate 的 `cargo`（缺 MSVC linker）；Android CI run #4（head `f3a0b38`）的构建步骤已完整编译成功（735 秒，总耗时 962 秒），补丁 0001/0002 应用并还原成功（含新增 `spatial.rs`）。完整验证范围见第 7 节。
- **文档**：新增本 Release Notes 与 [README-zh.md](./README-zh.md)；内容依据当前 Android 源码与上游文档核对，不沿用与 Android 实际能力不符的旧口径。

**本版不新增：** 新音源、本地音乐、音乐下载、厂商官方音效、任何闭源 HRTF/脉冲响应数据或 Apple/Sony 官方功能。

---

### v1.4 本次修复

- **本版没有单独确认的缺陷修复项。** 这是一个以新增空间渲染器为核心的功能版本；未把尚未确认的既有问题列入修复。

---

### v1.5 空间渲染器说明

#### 5.1 定位与声明

本版新增的是**风格化的参数 HRTF/双耳模拟**，用自研 DSP 在立体声进入输出设备前制造方向感与空间感。它属于本项目新增的实现，**不是**从 Apple 或 Sony 产品中提取、授权或翻译而来的算法。

> **界面声明原文：**「以下为风格化 HRTF 模拟，并非 Apple 或 Sony 官方渲染器/算法，不含厂商闭源数据。」
>
> 「Apple 风格」「Sony 风格」只是对调音倾向的描述（清晰聚焦 / 宽广厚实等），与 Apple Inc.、Sony Group Corporation 无隶属、合作或背书关系，也不代表相应厂商设备、官方音效或 Spatial Audio 功能。没有使用、嵌入或从两家的专有/商标空间音频数据、HRTF、脉冲响应、代码中衍生；未加载第三方 HRTF 数据集。相关商标归其权利人所有。

#### 5.2 入口、范围与行为

- **入口：** 行动模式 → 底部「设置」→「高级音频设置」→「FX」→「空间渲染器」。
- **只在行动模式提供：** 驻派模式没有该设置，仍使用原有 Qt 播放链路与默认参数；高级音频设置页提示「只在当前模式生效 / 其他模式使用默认音频链路和参数」。
- **默认 Off，自动持久化：** 四档选择会立即写入并保存，重启后保留；旧版配置缺少该字段时按 Off 处理。
- **独立于「启用 FX」：** 关闭「启用 FX」不会关闭空间渲染器；开启后 payload 的 `enabled`/`requiresSession` 为 true。实际 DSP 只在已有播放会话时应用，否则等待音频会话。完全停用空间处理请把该渲染器切回 Off。
- **与 Bit-perfect/原始流互斥：** Bit-perfect/原始流模式旁路全部软件 DSP；此时 crossfeed 级别为 0，`applied` 为空、`skipped` 中始终有整套 DSP 的通用旁路原因「Bit-perfect/原始流模式会旁路软件 DSP，以保证数据逐位输出」。所选非 Off 时再追加空间渲染器专属的「空间渲染器（…）已跳过…」；所选为 Off 时没有空间渲染器专属 applied/skipped，但通用旁路 skipped 仍在。正常（未启用 Bit-perfect/原始流）路径下，`applied` / `skipped` 是整套 DSP 的汇总。现有自动化测试覆盖 Bit-perfect/原始流 + Apple 风格，未单独覆盖 Bit-perfect/原始流 + Off 的 `skipped` 组合。需要空间渲染器时请关闭 Bit-perfect/原始流模式。**未启用 Bit-perfect/原始流模式时**，开启渲染器后音频经过软件 DSP，不再是逐位直通。
- **`skipped` 不向用户展示：** `LiteDspStatus.skipped` 只是内部记录；正常页面不显示 skipped 列表。`lite_audio_engine_section.dart:63` 以 `dsp.active || dsp.skipped.isNotEmpty` 决定是否显示「播放引擎」标题，设置页状态只按 `dspStatus.active`（`applied.isNotEmpty`）显示「处理中」/「等待」。界面不会明确提示「已跳过」，请自行确认已关闭 Bit-perfect/原始流模式。
- **Off：** 不处理空间渲染；其他音频处理（EQ、Dynamics、卷积等）是否生效仍由各自开关决定。

#### 5.3 四档选择

| 选项（界面名） | 调音取向（界面文案） | 参数概要（以 `spatial.rs` 为准） | 默认 |
| --- | --- | --- | --- |
| **Off** | 关闭，保持原始立体声 | 不处理；crossfeed 级别 0 | ✅ |
| **Apple 风格** | 清晰聚焦、通透明亮，适中声场 | 30° 虚拟扬声器、2 条短反射、`wet_mix` 0.80、低频管理 170 Hz / +1.0 dB；耳廓滤波 5.6 kHz +2.0 dB、10 kHz 高架 +1.5 dB、8.8 kHz −1.0 dB（Q 2.4） | |
| **Sony 风格** | 宽广厚实、氛围感强，低频更饱满 | 44° 虚拟扬声器（最长 ITD）、4 条反射、`wet_mix` 0.88、低频管理 150 Hz / +2.5 dB；耳廓滤波 140 Hz 低架 +2.0 dB、2.6 kHz +1.2 dB、9.5 kHz 高架 +2.0 dB、7.2 kHz 窄峰 −1.8 dB（Q 1.8） | |
| **Studio 中性** | 中性克制、轻微声场，音染最小 | 18° 虚拟扬声器、2 条轻微反射、`wet_mix` 0.62、低频管理 200 Hz / 0 dB（无低频架）；耳廓滤波仅 6.5 kHz +0.3 dB、11.5 kHz 高架 +0.5 dB | |

- 参数口径：`wet_mix` 是湿声占比（`out = in × (1 − wet_mix) + wet × wet_mix`，其中 `wet` 是双耳直达、头影、耳廓滤波、早期反射与低频管理合成的湿声信号）；低频管理增益只加入湿声路径，并会被 `wet_mix` 再次缩放。表中 dB 为滤波器/增益参数与调音目标，不是整链实测频响或声学测量结论；presence、搁架与低频提升均非实测结果。
- 内部级别：0 = Off，4 = Apple 风格，5 = Sony 风格，6 = Studio 中性（复用 Flick crossfeed 级别）。1–3 为旧 BS2B 档位，保留兼容但不在界面提供。
- 上述听感是**调音目标**，不是实测结论；没有与 Apple/Sony 设备进行对照，也没有「等效」结论。
- 所选风格受耳机、音源、内容、音量与个人听感影响；本版**未做真机听感、盲听或客观测量**，不保证所有内容/设备上的效果或主观提升。

#### 5.4 实现概要

- 新增 `third_party/Flick/rust/src/audio/spatial.rs`，并从 Flick 的 crossfeed 级别 4–6 接入既有 DSP 链；Flutter 侧负责枚举/持久化、payload 构造（`enabled`/`requiresSession`）、通过既有 `setCrossfeed` 传入级别，以及在 FX 页展示选项与声明。
- 声学链：两个位于听者前方一定角度的虚拟扬声器 → 每声道到达双耳；同侧直达；对侧经 Woodworth 球头近似 ITD、双极点头影低通（影响 ILD 的频率分布）与对侧增益；每耳以少量 RBJ biquad 做耳廓/耳道染色；最多 4 条阻尼、分数延迟的早期反射；低频汇总为单声道加入湿声（低频管理）；干湿混合；平滑无记忆软限幅（0.75 以下线性，上限 0.98）。延迟环按 40 ms 名义时长计算容量并向上取 2 的幂（至少 64 帧），实际容量 ≥ 40 ms；左右对称；非立体声缓冲原样通过。
- 实时性：`process` 在交错 f32 立体声缓冲上原地处理、不分配；分配仅发生在初始化与（容量变化时的）采样率重绑定。仅使用现有依赖与现有 FFI。
- 四档的主要差异来自虚拟扬声器角度（决定 ITD、头影截止与对侧增益）、耳廓滤波器组合、反射抽头数量/延迟/增益/阻尼、湿声比例及低频架等参数。参数只是调音选择，不是对厂商产品的复刻或测量建模。
- Flick 子模块的改动通过 `patches/flick/` 中的补丁随主仓库交付，正式构建入口会自动应用与还原；补丁已通过 0001 → 0002 顺序 apply 检查（见第 7 节）。

#### 5.5 尚未验证

- 四档切换是否在真机上即时生效、是否持久化、关闭「启用 FX」后是否仍生效、Bit-perfect/原始流是否确实旁路、模式切换后是否按预期为 Off：**均未真机验证**。
- 是否有爆音/削波/过度染色/声像异常，是否影响不同采样率、USB DAC（UAC2）、蓝牙、耳机阻抗与灵敏度：**未验证**。
- 频响、ITD/ILD、串扰、延迟、失真等客观测量，盲听或 AB 对比，CPU/内存/延迟/耗电影响：**未做**。
- 本版没有与 Apple、Sony 或任何厂商的空间音频进行对比，也没有「官方算法」「官方音效」「与厂商设备相同」的结论或暗示。

---

### v1.6 APK 校验信息

| 字段 | 值 |
| --- | --- |
| APK 文件名 | `Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk` |
| APK 大小 | `114,053,678` 字节（PowerShell `Length`：`114053678`） |
| SHA-256（64 位十六进制） | `CC85ABC69A88765650431E98961166C0B922B7486DA2D7C6D32D60CFC4566E0E` |
| 包名 | `rhine.music.database` |
| versionName / versionCode | `0.1231.1271` / `12311271` |
| 系统 / 架构 | `minSdk 28`、`targetSdk 36`；仅 `arm64-v8a` |
| 签名类型 | v3 签名（`v1=false`、`v2=false`；`minSdk 28` 支持）；维护者个人 release 签名（非 debug，非 CI 未签名产物） |
| 签名校验 | `zipalign -c -p 4` 通过；`apksigner verify --print-certs` 通过 |
| 签名证书 SHA-256 | `A6:48:74:20:C1:68:ED:37:7F:D9:1A:F0:14:54:69:9F:09:0D:F6:BB:0B:B7:C8:A3:32:54:58:8D:6C:1B:7C:1D` |
| 证书 DN / 密钥 | `CN=Rhine Spatial Audio Personal, O=Hty184, C=CN`；RSA 2048 |
| 构建 run | [#49690434379](https://github.com/Hty184/Rhine-Music-Database-Flutter/actions/runs/49690434379)（run #4，job `153062468185`） |
| CI 结果 | `completed / success`（`workflow_dispatch`，`feature/android-spatial-audio`，head `f3a0b38`） |
| CI 耗时 / 步骤 | 总耗时 962 秒（16 分 02 秒，01:11:19Z→01:27:21Z）；构建步骤 735 秒成功；补丁 0001/0002 应用并还原成功（含新增 `spatial.rs`） |
| CI 产物（不是发布包） | artifact `RMD-12311271-android-arm64-v8a-unsigned`（artifact ID `16952305660`，`114,047,750` 字节，未签名，不能安装或分发） |
| 发布附件 | APK 与 `SHA256SUMS.txt`（内容为上述 SHA-256 与文件名） |
| 构建提交 | `f3a0b38`（上游基线 `1d6c198`） |
| 发布日期 | 2026-12-16 |

本次发布前已实际执行 `zipalign -c -p 4` 与 `apksigner verify --print-certs`，均通过；结果为 v3 签名（`v1=false`、`v2=false`；`minSdk 28` 支持），证书 DN 与 RSA 2048 见上表。证书 SHA-256 见上表，可由 `apksigner` 输出核对。

**用户校验方法（Windows PowerShell）：**

```powershell
Get-Item ".\Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk" | Select-Object Name, Length
Get-FileHash -Algorithm SHA256 ".\Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk"
```

Windows CMD 可用 `certutil -hashfile "Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk" SHA256`；Linux/macOS 可用 `sha256sum`。将输出的 64 位十六进制与上表逐字比对（大小写不敏感）；文件名和字节数也应一致。发布页另提供 `SHA256SUMS.txt`，内容为上述 SHA-256 与文件名，可相互核对。

安装了 Android SDK Build-Tools 的用户（可选）可核对签名证书：

```powershell
apksigner verify --print-certs ".\Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk"
```

输出中的 `Signer #1 certificate SHA-256 digest` 应与上表「签名证书 SHA-256」去掉冒号后一致。本版为个人 release 签名证书，**与官方 APK 的证书不同**；证书摘要不是密钥，可以公开，但不要从任何地方下载所谓「签名密钥/口令」。

**校验不通过时：** 不要安装；删除本地文件后从发布页重新下载并重新计算。若仍不一致，请通过 [Issues](https://github.com/Hty184/Rhine-Music-Database-Flutter/issues) 报告，并附上文件名、大小、计算出的 SHA-256 与来源链接。

---

### v1.7 验证范围与未验证项

#### 7.1 验证结果（截至 2026-12-16）

下表区分已执行的静态核对、自动化检查与未验证项。未验证不等于失败，但也不代表通过。

| 验证项 | 方法 | 状态 | 证据 / 结果 |
| --- | --- | --- | --- |
| 文档与源码静态核对 | 对照 README、AGENTS、docs、Android 源码与构建提交 `f3a0b38` | **已做（仅静态）** | 依据列于 [README-zh.md 第 10 节](./README-zh.md#10-来源与致谢)；不是运行验证 |
| Rust DSP 模块级单元测试（standalone / slice crate） | standalone `rustc --test` harness 载入真实 `spatial.rs` + `crossfeed.rs`；另在仅含这两个模块的 slice crate 上执行 `cargo test --lib --offline --target x86_64-pc-windows-gnu` | **已验证（仅模块级）** | 两种方式均 `test result: ok. 23 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out`（spatial 11 + crossfeed 12；slice crate exit 0）；`engine.rs`/`audio_api.rs` 的新增接入代码仅做静态审阅（未编译、未链接执行）；**不等于整个 Flick crate 或真机通过** |
| Rust 完整 crate 编译 / `cargo test` | `cargo test --lib --manifest-path third_party/Flick/rust/Cargo.toml`（完整 crate） | **本机未运行 `cargo test`；Android CI 编译已通过** | 本机工具链缺 MSVC linker，完整 Flick crate 的 `cargo` 未在本机跑通；GitHub Actions run #4（head `f3a0b38`）的构建步骤 735 秒成功，完整编译 Rust（见下方 APK 构建行与第 6 节）。模块级 23 项不能替代完整 crate 测试或真机结果 |
| Flick 补丁顺序应用 | 临时 clean baseline：`git apply --check 0001` → apply → `git apply --check 0002` → apply → `--reverse --check`；`git diff --check` | **已验证（补丁检查）** | 全部 exit 0；`git diff --check` 无空白错误；0001 未改，0002 为 61,180 bytes、6 文件、+1359/−23（仅 Rust 六个文件）；**未执行完整 cargo 编译** |
| Flutter 静态分析 / 空白检查 | `dart analyze`（10 个改动/相关文件）；`git diff --check`；另核对目录级 `dart analyze lib/lite/audio test/lite/audio` | **已做（局部）** | 10 个改动/相关文件：`No issues found!`（exit 0）；`git diff --check` exit 0；目录级 `lib/lite/audio test/lite/audio` 仅 1 条既有 warning：`lite_audio_engine_section.dart:270:8` 的 `_engineName` 未使用（该文件本次未改）；未单独运行 `dart format` 检查 |
| Flutter 相关测试（本次 `test/lite/audio` 范围） | 2026-12-16 复跑：`flutter test test/lite/audio -r expanded --suppress-analytics` | **已通过（局部范围）**：exit 0，`+82: All tests passed!`，16 s | 首轮 69 pass / 11 fail（10 项 pending timer、1 项测试替身缺 getter）；修复后另暴露 1 项此前被加载失败遮蔽的 Windows 路径期望；合计 12 项测试代码问题均已修正（产品逻辑未改）；`pubspec.lock` 哈希前后一致。仅 `test/lite/audio`，不是全量测试，也未验证真机 |
| 既有测试全量回归 | 全量 Flutter 与其他自动化测试 | **未运行** | 未运行，本说明不声称全量测试通过 |
| APK 构建（GitHub Actions） | Android CI run #4（run 与结果见第 6 节） | **已通过** | run ID `49690434379`，completed / success，`workflow_dispatch`（`feature/android-spatial-audio`，head `f3a0b38`）；总耗时 962 秒（16 分 02 秒），构建步骤 735 秒成功；补丁 0001/0002 应用并还原成功（含新增 `spatial.rs`）；产出未签名 artifact `RMD-12311271-android-arm64-v8a-unsigned`（artifact ID `16952305660`，114,047,750 字节，未签名，不是发布包） |
| 发布 APK 本地个人 release 签名 | `zipalign -c -p 4`；`apksigner verify --print-certs` | **已通过** | `zipalign -c -p 4` 通过；`apksigner verify --print-certs` 通过；v3 签名（`v1=false`、`v2=false`；minSdk 28 支持）；证书 SHA-256 `A6:48:74:20:C1:68:ED:37:7F:D9:1A:F0:14:54:69:9F:09:0D:F6:BB:0B:B7:C8:A3:32:54:58:8D:6C:1B:7C:1D`；DN `CN=Rhine Spatial Audio Personal, O=Hty184, C=CN`；RSA 2048。证书摘要不是密钥 |
| 发布 APK 文件大小与 SHA-256 | 对发布附件计算并登记 | **已登记** | 文件 `Rhine-Music-Database-v0.1231.1271-spatial.1-android-arm64-v8a.apk`；`114,053,678` 字节；`CC85ABC69A88765650431E98961166C0B922B7486DA2D7C6D32D60CFC4566E0E`；发布页另附 `SHA256SUMS.txt`（上述 SHA-256 + 文件名） |
| APK 元数据 | 核对发布 APK 元数据 | **已核对** | package `rhine.music.database`；versionCode `12311271`；versionName `0.1231.1271`；minSdk 28；targetSdk 36；仅 `arm64-v8a` |
| 真机安装 / 首次启动 | Android 9+ arm64 真机 | **未验证** | 尚无真机记录 |
| 权限与同意门实测 | Android 13 / 9 通知、存储、CN/EU 弹窗 | **未验证** | 仅有源码/文档核对 |
| 空间渲染器四档切换与即时生效 | 真机播放中逐档切换 | **未验证** | — |
| 空间渲染器持久化与重启恢复 | 选档 → 杀进程 → 重启 | **未验证** | — |
| 关闭「启用 FX」后渲染器仍生效 | 真机操作 | **未验证** | — |
| Bit-perfect / 原始流旁路与内部 skipped 记录 | 自动化测试 + 真机播放 | **未验证** | 自动化测试覆盖 Bit-perfect/原始流 + Apple 风格时内部 skipped 组成；真机是否确实旁路未验证；UI 不显示跳过明细 |
| 模式切换（行动 ↔ 驻派）后行为 | 真机操作 | **未验证** | — |
| 登录、搜索、歌单、歌词、评论、MV、后台/通知/蓝牙/USB DAC 回归 | 真机回归 | **未验证** | 既有功能仍需回归，不应声称本版「全部正常」 |
| 覆盖升级 / 降级 / 卸载重装 | 真机操作 | **未验证** | 第 2 节为 Android 平台规则说明，不是实测结论 |
| 客观音质（频响/串扰/延迟/失真）、盲听、CPU/内存/耗电/发热 | 测量或盲听 | **未验证** | 没有任何对比或测量数据 |

> **Flutter 测试说明（截至 2026-12-16）：** 本次 `test/lite/audio` 共 82 项，2026-12-16 复跑 `flutter test test/lite/audio -r expanded --suppress-analytics` exit 0、`+82: All tests passed!`（16 s）。首轮 69 pass / 11 fail（10 项 pending timer、1 项测试替身缺 getter）；修复后另暴露 1 项此前被加载失败遮蔽的 Windows 路径期望；合计 12 项测试代码问题均已修正（未改产品逻辑）。`dart analyze` 只覆盖 10 个改动/相关文件，目录级另有 1 条既有 `_engineName` warning（不属于本次改动）。该结果仅覆盖 `test/lite/audio`，不代表全量测试、完整 `cargo` 或真机通过。

#### 7.2 验证边界

- 本版有证据支持的是源码静态核对、上述局部自动化测试、补丁顺序应用检查与模块级 Rust 测试，以及 GitHub Actions run #4 的完整构建、发布 APK 的签名验签与大小/SHA-256 登记；**没有真机安装、听感、兼容性或性能验证，也没有与 Apple/Sony 设备的对比**。
- 自动化测试只覆盖测试所涉及的逻辑，**不等于**真机音频路径、听感或兼容性通过；部分通过、未运行或环境受限的项目不应被表述为通过。
- 本版没有使用 Apple 或 Sony 的官方算法、闭源 HRTF 数据或商标素材，也不是官方音效；「Apple 风格」「Sony 风格」仅指调音倾向。
- 本版使用个人 release 签名，**不能直接覆盖安装官方版**；请先卸载同包名旧版（会清空应用数据）。

#### 7.3 尚未执行的真机验证

截至 2026-12-16，以下真机验证均未执行：

- 用 release 签名 APK 在 Android 9+ arm64 真机上安装与首次启动；
- 同意门与模式选择 → 进入行动模式 → 普通有线耳机播放；
- 逐档切换 Off / Apple 风格 / Sony 风格 / Studio 中性，验证即时生效、重启后持久化；
- 关闭「启用 FX」后确认渲染器仍生效；
- 开启 Bit-perfect/原始流后确认旁路生效（界面不显示跳过明细）；
- 切回驻派模式再切回行动模式后的行为；
- 蓝牙 / USB DAC（若有）与不同采样率下的稳定性、延迟与音质；
- 登录、搜索、歌词、评论、MV、后台播放等既有功能回归；
- 客观音质测量（频响/串扰/延迟/失真）、盲听、CPU/内存/延迟/耗电/发热；
- 覆盖升级、降级、卸载重装。

---

### v1.8 源码与构建方式

#### 8.1 源码

- 本版源码（Tag）：<https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/v0.1231.1271-spatial.1>
- 本版源码（分支 `feature/android-spatial-audio`）：<https://github.com/Hty184/Rhine-Music-Database-Flutter/tree/feature/android-spatial-audio>
- 上游仓库：<https://github.com/Rhine-Music-Database/Rhine-Music-Database-Flutter>
- 本版 tag：`v0.1231.1271-spatial.1`；分支：`feature/android-spatial-audio`；构建提交：`f3a0b38`；上游基线：`1d6c198`。
- **构建提交与 Tag 的关系：** Tag 指向的最终提交在构建提交 `f3a0b38` 之上仅追加文档（`README-zh.md`、`RELEASE-NOTES.md`、`README.md`）；APK 由 `f3a0b38` 的 Actions run 构建，Tag 指向的文档提交不是 CI head。
- 本版改动落点：
  - Flutter：`lib/lite/audio/lite_audio_models.dart`、`lib/lite/audio/lite_audio_dsp.dart`、`lib/lite/audio/flick/lite_flick_dsp_port.dart`、`lib/lite/audio/pages/lite_audio_fx_section.dart`
  - 测试：`test/lite/audio/` 下模型、DSP、端口、设置页与 FX 页相关测试
  - Flick（Rust）：`third_party/Flick/rust/src/audio/spatial.rs`（新增）、`crossfeed.rs`、`engine.rs`、`commands.rs`、`mod.rs` 与 `api/audio_api.rs`；已生成 `patches/flick/0002-spatial-renderers.patch`（61,180 bytes，SHA-256 `53A994095F4550BB75F2B483698708DDB510163828E7187FD52C7F28A23FF8FD`），并在临时 clean baseline 上通过 0001 → 0002 顺序 apply 的补丁检查（详见第 7 节）。Flick 基线为 `c6cb115`
  - 文档：`README-zh.md`、`RELEASE-NOTES.md`、`README.md`（顶部中文入口）

#### 8.2 构建方式（正式入口）

前置条件（完整说明见仓库 `docs/ANDROID.md` 与 `README.md`）：Flutter/Dart（按 `pubspec.lock`）、Qt 6.12.0 Android kit、Android SDK、NDK、JDK 21、Node.js、Python 3、CMake 3.24+、Ninja 等。

```powershell
git clone https://github.com/Hty184/Rhine-Music-Database-Flutter.git
cd Rhine-Music-Database-Flutter
git checkout v0.1231.1271-spatial.1
git submodule update --init --depth 1 third_party/qt
git submodule update --init --depth 1 third_party/Flick   # 必须；否则补丁脚本会跳过 Flick 补丁
npm ci
npm run build:qt:android -- --check   # 环境预检；必要时按 docs/ANDROID.md 准备 Qt
npm run build:flutter:android         # 正式 release 构建入口
```

- 调试构建：在正式命令后加 `-- --debug`。**不要**用裸 `flutter build apk` 作为正式构建入口：它会跳过 Qt staging、native 编译、ABI 分片、版本码校正与 APK 审计；确实需要时须显式 `--target lib/android_entrypoints.dart`。
- 构建产物：`build/app/outputs/flutter-apk/app-arm64-v8a-release.apk`（debug 为 `...-debug.apk`）。每次构建会覆盖同名文件，请另存并当场记录大小与 SHA-256。
- **Flick 补丁：** 正式构建脚本会在编译前自动应用 `patches/flick/*.patch`，并在构建结束（成功或失败）后还原 `third_party/Flick`；不要手动保持 Flick 子模块 dirty。补丁与 Flick 基线不匹配时构建脚本会直接失败。
- **本地构建 Flick 补丁前提：** 如果本地 `third_party/Flick` 不是通过子模块初始化获得（目录下没有 `.git`，例如从 tarball/压缩包解压），`scripts/flick-patches.cjs` 会认为子模块未初始化，**跳过全部 Flick 补丁**且不报错，该次本地构建的产物不会包含 `spatial.rs`。本地构建时请务必先按上面命令初始化 Flick 子模块（基线 `c6cb115`），确认补丁 0001 → 0002 按序应用；必要时可手动应用并核对 `spatial.rs` 已进入本次编译。**只有补丁应用记录与实际源码都确认包含空间渲染器，该次构建的 APK 才包含本功能。** GitHub Actions 工作流（`.github/workflows/flutter.yaml`）在 checkout 后显式执行 `git submodule update --init --depth 1 third_party/Flick`（第 51–54 行），因此 CI 的 Flick 带 `.git`，构建脚本会按 0001 → 0002 应用补丁。
- **签名：** 未经配置的本机构建会使用本机调试签名，不适合发布，也不能覆盖正式版。**本版发布 APK 由维护者在本地用个人 release 密钥签名**；私钥、口令与 keystore 不进入仓库、CI、文档或聊天记录。证书 SHA-256 见第 6 节，可用 `apksigner verify --print-certs` 核对。
- **GitHub Actions：** 工作流为 `.github/workflows/flutter.yaml`，与本地共用 `npm run build:flutter:android`。它在 `actions/checkout`（`submodules: false`）之后显式执行 `git submodule update --init --depth 1 third_party/Flick`（第 51–54 行），因此 **CI 的 Flick 是带 `.git` 的 git 子模块，构建脚本会按 0001 → 0002 应用补丁，不会跳过**。CI 不持有发布签名私钥，其 artifact（名称 `RMD-<versionCode>-android-arm64-v8a-unsigned`）是未签名构建产物，不能作为本版安装包。本次 run #4（ID `49690434379`）completed / success，head `f3a0b38`；总耗时 962 秒（16 分 02 秒），构建步骤 735 秒成功，补丁 0001/0002 应用并还原成功（含新增 `spatial.rs`）；产出 artifact `RMD-12311271-android-arm64-v8a-unsigned`（artifact ID `16952305660`，114,047,750 字节，未签名）。详见第 6 节。
- 本版发布 APK 的附件文件名、大小与 SHA-256 见第 6 节；发布页附件另含 `SHA256SUMS.txt`。`app-arm64-v8a-release.apk` 只是工作区构建路径，不一定等于发布附件名。

---

*本说明依据 2026-12-16 的源码与实测记录整理。当前 v2 的 APK 附件、SHA-256、签名说明、构建证据与验收结果以 [v0.1231.1272 Release](https://github.com/Hty184/Rhine-Music-Database-Flutter/releases/tag/v0.1231.1272) 为准；v1 历史产物的对应信息以 v1.6 及其发布页为准。若本说明与源码或实际产物不一致，以源码与发布产物为准，并通过 [Issues](https://github.com/Hty184/Rhine-Music-Database-Flutter/issues) 告知。*
