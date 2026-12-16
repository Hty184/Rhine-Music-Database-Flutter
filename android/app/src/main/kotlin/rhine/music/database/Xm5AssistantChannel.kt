package rhine.music.database

import android.app.Activity
import android.util.Log
import com.xm5.spatial.MainActivity as Xm5SpatialActivity
import io.flutter.plugin.common.BinaryMessenger
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel

/**
 * XM5 空间助手（Sony 1000X 空间音频 / Shizuku 诊断）的 LiteMode 启动通道。
 *
 * 通道名与方法名是跨语言契约，Dart 侧 `lib/lite/platform/xm5_assistant.dart` 必须逐字一致：
 *   - channel: `rhine.music.database/xm5_assistant`
 *   - method:  `open`（无参数）
 *   - 成功：`result.success(true)`，随后 `com.xm5.spatial.MainActivity` 进入前台；
 *   - 失败：`result.error("XM5_ASSISTANT_LAUNCH_FAILED", message, null)`（PlatformException）。
 *
 * 真正的启动逻辑只在 `com.xm5.spatial.MainActivity.launch(Context)` 一处，FullMode 的 Qt
 * 也通过 QJniObject 调同一个静态方法；这里不复制 Intent 细节，也不预检 Shizuku 状态
 * （未安装/未授权 Shizuku 时助手页面自身会给引导，仍应能打开页面）。
 *
 * 仅在 ModeFlutterActivity（LiteMode）安装；FullMode 是 QtActivity，不创建 Flutter engine。
 */
class Xm5AssistantChannel private constructor(
    private val activity: Activity,
) : MethodChannel.MethodCallHandler {

    companion object {
        const val CHANNEL = "rhine.music.database/xm5_assistant"

        /** Dart 侧按 PlatformException.code 可识别的唯一失败码；成功后返回 true。 */
        const val ERROR_LAUNCH_FAILED = "XM5_ASSISTANT_LAUNCH_FAILED"

        private const val TAG = "RhineXm5Assistant"
        private const val METHOD_OPEN = "open"

        @Volatile
        private var installed: Xm5AssistantChannel? = null

        @Volatile
        private var installedMessenger: BinaryMessenger? = null

        /** 装配到当前 engine 的 messenger（Activity 重建时新建对象，与 GalleryChannel 同策略）。 */
        fun install(messenger: BinaryMessenger, activity: Activity) {
            val channel = Xm5AssistantChannel(activity)
            MethodChannel(messenger, CHANNEL).setMethodCallHandler(channel)
            installed = channel
            installedMessenger = messenger
        }

        /** 归属校验后摘 handler：旧宿主的 onDestroy 不能拆掉新宿主刚装上的通道。 */
        fun uninstall(messenger: BinaryMessenger?) {
            if (installed == null || installedMessenger !== messenger || messenger == null) {
                return
            }
            MethodChannel(messenger, CHANNEL).setMethodCallHandler(null)
            installed = null
            installedMessenger = null
        }
    }

    override fun onMethodCall(call: MethodCall, result: MethodChannel.Result) {
        if (call.method != METHOD_OPEN) {
            result.notImplemented()
            return
        }
        try {
            if (activity.isFinishing || activity.isDestroyed) {
                result.error(ERROR_LAUNCH_FAILED, "当前页面已关闭，无法打开 XM5 空间助手", null)
                return
            }
            // 与 FullMode/Qt 共用同一个启动契约：显式 Intent 指向不导出的子 Activity；
            // 传 Activity 不加 NEW_TASK，返回键回到 Lite 设置页。
            Xm5SpatialActivity.launch(activity)
            result.success(true)
        } catch (error: Throwable) {
            Log.w(TAG, "无法打开 XM5 空间助手", error)
            val detail = error.message?.takeIf { it.isNotBlank() } ?: error.javaClass.simpleName
            result.error(ERROR_LAUNCH_FAILED, "无法打开 XM5 空间助手：$detail", null)
        }
    }
}
