import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:rhine_music_database/lite/platform/xm5_assistant.dart';

const MethodChannel _channel = MethodChannel(xm5AssistantChannelName);

class _ThrowingChannel extends MethodChannel {
  _ThrowingChannel() : super('rhine.music.database/xm5_assistant_throwing');

  @override
  Future<T?> invokeMethod<T>(String method, [dynamic arguments]) async {
    throw Exception('transport down');
  }
}

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();
  final TestDefaultBinaryMessenger messenger =
      TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger;

  tearDown(() {
    messenger.setMockMethodCallHandler(_channel, null);
    debugDefaultTargetPlatformOverride = null;
  });

  test('is supported on Android only', () {
    expect(Xm5Assistant.isSupported, isTrue);
    debugDefaultTargetPlatformOverride = TargetPlatform.iOS;
    expect(Xm5Assistant.isSupported, isFalse);
    debugDefaultTargetPlatformOverride = TargetPlatform.android;
    expect(Xm5Assistant.isSupported, isTrue);
    debugDefaultTargetPlatformOverride = null;
  });

  test(
    'open invokes the open method without arguments and reports success',
    () async {
      final List<MethodCall> calls = <MethodCall>[];
      messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
        calls.add(call);
        return true;
      });

      final Xm5AssistantResult result = await const Xm5Assistant().open();

      expect(result.ok, isTrue);
      expect(result.message, isNull);
      expect(calls, hasLength(1));
      expect(calls.single.method, xm5AssistantOpenMethod);
      expect(calls.single.arguments, isNull);
    },
  );

  test('false and null results become a retryable failure', () async {
    for (final Object? reply in <Object?>[false, null]) {
      messenger.setMockMethodCallHandler(
        _channel,
        (MethodCall call) async => reply,
      );
      final Xm5AssistantResult result = await const Xm5Assistant().open();
      expect(result.ok, isFalse);
      expect(result.message, '无法打开 XM5 空间助手，请稍后重试');
    }
  });

  test(
    'PlatformException keeps native messages without duplicating the prefix',
    () async {
      messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
        throw PlatformException(
          code: 'XM5_ASSISTANT_LAUNCH_FAILED',
          message: '无法打开 XM5 空间助手：Activity 未找到',
        );
      });
      Xm5AssistantResult result = await const Xm5Assistant().open();
      expect(result.ok, isFalse);
      expect(result.message, '无法打开 XM5 空间助手：Activity 未找到');

      messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
        throw PlatformException(
          code: 'XM5_ASSISTANT_LAUNCH_FAILED',
          message: 'Shizuku 未运行',
        );
      });
      result = await const Xm5Assistant().open();
      expect(result.message, '无法打开 XM5 空间助手：Shizuku 未运行');

      messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
        throw PlatformException(code: 'XM5_ASSISTANT_UNAVAILABLE');
      });
      result = await const Xm5Assistant().open();
      expect(result.message, '无法打开 XM5 空间助手（错误码：XM5_ASSISTANT_UNAVAILABLE）');
    },
  );

  test(
    'MissingPluginException points at a build without the native channel',
    () async {
      messenger.setMockMethodCallHandler(_channel, null);
      final Xm5AssistantResult result = await const Xm5Assistant().open();
      expect(result.ok, isFalse);
      expect(result.message, 'XM5 空间助手暂不可用：当前安装包未集成该功能，请更新应用后重试');
    },
  );

  test('non-Android platforms do not touch the channel', () async {
    debugDefaultTargetPlatformOverride = TargetPlatform.iOS;
    int calls = 0;
    messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
      calls++;
      return true;
    });
    final Xm5AssistantResult result = await const Xm5Assistant().open();
    expect(result.ok, isFalse);
    expect(result.message, 'XM5 空间助手仅支持 Android 设备');
    expect(calls, 0);
  });

  test('unexpected transport errors become a generic failure', () async {
    final Xm5AssistantResult result = await Xm5Assistant(
      channel: _ThrowingChannel(),
    ).open();
    expect(result.ok, isFalse);
    expect(result.message, '无法打开 XM5 空间助手，请稍后重试');
  });
}
