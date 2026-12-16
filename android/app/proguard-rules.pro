# Qt 的 Android Java 桥由 C++ 通过 JNI 按名字查找：QtNative / QtWindow / QtInputDelegate /
# QtLoader / QtEmbeddedDelegate / QtView.addQtWindow 等都没有可供 R8 追踪的静态引用。
# Qt6Android.jar 自身不带 consumer rules，release 的 R8 一旦重命名或裁剪这些成员，
# GetMethodID / GetStaticMethodID 就会落空，嵌入场景无法创建。
-keep class org.qtproject.qt.android.** { *; }

# C++ reaches these classes by their exact JVM names and static methods. R8 has
# no static reference to the call sites, so release builds otherwise rename or
# strip start/update/stop/save and fail at runtime with NoSuchMethodError.
-keep class rhine.music.database.RhineMediaService { *; }
-keep class rhine.music.database.ModeSwitchBridge { *; }
-keep class rhine.music.database.RhineWindowBridge { *; }

# Flick's Rust library exports JNI symbols using this exact class name and
# method names. Renaming or stripping these methods breaks direct USB.
-keep class com.mossapps.flick.MainActivity { *; }
-keep class com.mossapps.flick.FlickEngine { *; }

# XM5 空间助手（com.xm5.spatial）由原独立 App v0.4.4 整包并入。原 release 是
# minifyEnabled=false（类名、成员名原样），并入 Rhine 后 release 才第一次经过 R8；
# 这里整体保活并禁止重命名，不要收窄成只 keep launch()：
#   * FullMode 的 Qt 通过 QJniObject 按名调用
#     com.xm5.spatial.MainActivity.launch(android.content.Context)；
#   * Shizuku UserService 在 :xm5_audio 进程里按 ComponentName 里的类名反射实例化
#     com.xm5.spatial.Xm5ShizukuService，AIDL 的 IXm5ShizukuService / Stub 也依赖稳定类名；
#   * 诊断页反射访问框架隐藏的 AudioManager / Spatializer 接口，并把类名、方法签名写进
#     诊断文本；旧版未混淆的输出语义依赖这些名字。
# 只有 com.xm5.spatial 一个包（约 140KB 源码），整体保留的成本可忽略。
-keep class com.xm5.spatial.** { *; }

# Shizuku 的 ContentProvider 由系统按 manifest 中的类名实例化。13.1.5 provider AAR 的
# consumer 规则只保 BinderContainer，manifest 组件保活交给 AGP 的 aapt 规则；这里显式
# 再保一次 Provider 入口，避免 release 合并/裁剪链路变化后绑定不到 Shizuku。
-keep class rikka.shizuku.ShizukuProvider { *; }
