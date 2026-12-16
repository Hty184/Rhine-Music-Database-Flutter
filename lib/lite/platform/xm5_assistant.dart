// [file] xm5_assistant.dart - 区块索引: [channel] [result] [open]
import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';

// [channel] Lite 宿主（ModeFlutterActivity）注册的 XM5 空间助手通道。
const String xm5AssistantChannelName = 'rhine.music.database/xm5_assistant';

/// 打开 App 内 XM5 空间助手子活动；无参数。
const String xm5AssistantOpenMethod = 'open';

// [result] 打开结果；失败时 message 可直接展示在 SnackBar。
class Xm5AssistantResult {
  const Xm5AssistantResult.success() : ok = true, message = null;

  const Xm5AssistantResult.failure(this.message) : ok = false;

  final bool ok;
  final String? message;
}

// [open] 只负责唤起 App 内子活动，不检查 Shizuku；Shizuku 状态由子活动自己展示。
class Xm5Assistant {
  const Xm5Assistant({MethodChannel? channel})
      : _channel = channel ?? const MethodChannel(xm5AssistantChannelName);

  final MethodChannel _channel;

  /// EntryActivity 不安装该 channel；仅 Android Lite 宿主可用。
  static bool get isSupported =>
      !kIsWeb && defaultTargetPlatform == TargetPlatform.android;

  /// 原生成功时返回 `true`；失败统一走 `PlatformException`（旧安装包会抛
  /// [MissingPluginException]）。所有失败都转成可展示的 [Xm5AssistantResult]。
  Future<Xm5AssistantResult> open() async {
    if (!isSupported) {
      return const Xm5AssistantResult.failure('XM5 空间助手仅支持 Android 设备');
    }
    try {
      final bool? opened = await _channel.invokeMethod<bool>(
        xm5AssistantOpenMethod,
      );
      if (opened == true) return const Xm5AssistantResult.success();
      return const Xm5AssistantResult.failure('无法打开 XM5 空间助手，请稍后重试');
    } on MissingPluginException {
      return const Xm5AssistantResult.failure(
        'XM5 空间助手暂不可用：当前安装包未集成该功能，请更新应用后重试',
      );
    } on PlatformException catch (error) {
      return Xm5AssistantResult.failure(_platformFailureMessage(error));
    } on Object catch (_) {
      return const Xm5AssistantResult.failure('无法打开 XM5 空间助手，请稍后重试');
    }
  }

  static String _platformFailureMessage(PlatformException error) {
    final String detail = (error.message ?? '').trim();
    if (detail.isNotEmpty) {
      // 原生 message 已带「无法打开 XM5 空间助手：…」前缀，避免重复拼接。
      if (detail.contains('XM5 空间助手')) return detail;
      return '无法打开 XM5 空间助手：$detail';
    }
    final String code = error.code.trim();
    if (code.isNotEmpty) return '无法打开 XM5 空间助手（错误码：$code）';
    return '无法打开 XM5 空间助手，请稍后重试';
  }
}
