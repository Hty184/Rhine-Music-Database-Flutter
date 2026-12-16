import 'package:flutter/foundation.dart';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:rhine_music_database/basic/siren_controller.dart';
import 'package:rhine_music_database/data/settings/basic_settings_port.dart';
import 'package:rhine_music_database/lite/app/lite_theme.dart';
import 'package:rhine_music_database/lite/pages/lite_settings_page.dart';
import 'package:rhine_music_database/lite/platform/xm5_assistant.dart';

import '../lite_test_audio.dart';

const MethodChannel _channel = MethodChannel(xm5AssistantChannelName);
const ValueKey<String> _xm5RowKey = ValueKey<String>(
  'lite-setting-xm5-assistant',
);

void main() {
  testWidgets('Android row opens the XM5 assistant and success stays quiet', (
    tester,
  ) async {
    final TestDefaultBinaryMessenger messenger =
        tester.binding.defaultBinaryMessenger;
    final List<MethodCall> calls = <MethodCall>[];
    messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
      calls.add(call);
      return true;
    });
    addTearDown(() => messenger.setMockMethodCallHandler(_channel, null));

    await _pumpSettings(tester);

    expect(find.byKey(_xm5RowKey), findsOneWidget);
    expect(find.text('XM5 空间助手'), findsOneWidget);
    expect(find.text('WF-1000XM5 / Shizuku'), findsOneWidget);
    expect(find.text('打开'), findsOneWidget);

    await _tapXm5Row(tester);

    expect(calls, hasLength(1));
    expect(calls.single.method, xm5AssistantOpenMethod);
    expect(calls.single.arguments, isNull);
    expect(find.byType(SnackBar), findsNothing);
  });

  testWidgets('native failure message is shown in a SnackBar', (tester) async {
    final TestDefaultBinaryMessenger messenger =
        tester.binding.defaultBinaryMessenger;
    messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
      throw PlatformException(
        code: 'XM5_ASSISTANT_LAUNCH_FAILED',
        message: '无法打开 XM5 空间助手：Activity 未找到',
      );
    });
    addTearDown(() => messenger.setMockMethodCallHandler(_channel, null));

    await _pumpSettings(tester);
    await _tapXm5Row(tester);

    expect(find.byType(SnackBar), findsOneWidget);
    expect(find.text('无法打开 XM5 空间助手：Activity 未找到'), findsOneWidget);
  });

  testWidgets('missing native channel points at an old build', (tester) async {
    final TestDefaultBinaryMessenger messenger =
        tester.binding.defaultBinaryMessenger;
    // 老安装包没有注册该 channel：原生侧不返回结果（这里按框架等价行为
    // 用 MissingPluginException 模拟，TestDefaultBinaryMessenger 会返回 null）。
    messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
      throw MissingPluginException(
        'No implementation found for method ${call.method} on channel '
        '${_channel.name}',
      );
    });
    addTearDown(() => messenger.setMockMethodCallHandler(_channel, null));
    await _pumpSettings(tester);

    await _tapXm5Row(tester);

    expect(find.byType(SnackBar), findsOneWidget);
    expect(
      find.text('XM5 空间助手暂不可用：当前安装包未集成该功能，请更新应用后重试'),
      findsOneWidget,
    );
  });

  testWidgets('non-Android platforms hide the row and never invoke it', (
    tester,
  ) async {
    debugDefaultTargetPlatformOverride = TargetPlatform.iOS;
    addTearDown(() => debugDefaultTargetPlatformOverride = null);
    final TestDefaultBinaryMessenger messenger =
        tester.binding.defaultBinaryMessenger;
    int calls = 0;
    messenger.setMockMethodCallHandler(_channel, (MethodCall call) async {
      calls++;
      return true;
    });
    addTearDown(() => messenger.setMockMethodCallHandler(_channel, null));

    try {
      await _pumpSettings(tester);

      expect(find.byKey(_xm5RowKey), findsNothing);
      expect(find.text('XM5 空间助手'), findsNothing);
      expect(calls, 0);
      expect(Xm5Assistant.isSupported, isFalse);

      final Xm5AssistantResult result = await const Xm5Assistant().open();
      expect(result.ok, isFalse);
      expect(result.message, 'XM5 空间助手仅支持 Android 设备');
      expect(calls, 0);
    } finally {
      debugDefaultTargetPlatformOverride = null;
    }
  });
}

Future<void> _pumpSettings(WidgetTester tester) async {
  await tester.binding.setSurfaceSize(const Size(393, 760));
  addTearDown(() => tester.binding.setSurfaceSize(null));
  final BasicController controller = BasicController(
    audio: SilentLiteTestAudio(),
  );
  addTearDown(controller.dispose);
  final LiteSettingsController settings = LiteSettingsController(
    port: MemoryBasicSettingsPort(),
    controller: controller,
  );
  addTearDown(settings.dispose);
  await settings.load();
  await tester.pumpWidget(
    MaterialApp(
      theme: LitePalette.light.theme(Brightness.light),
      home: Scaffold(
        body: LiteSettingsPage(
          controller: controller,
          descriptor: null,
          settings: settings,
          onPlugins: () {},
          onAccount: () {},
          onAudioSettings: () {},
          modeControl: null,
        ),
      ),
    ),
  );
  await tester.pumpAndSettle();
}

Future<void> _tapXm5Row(WidgetTester tester) async {
  final Finder row = find.byKey(_xm5RowKey);
  await tester.ensureVisible(row);
  await tester.pumpAndSettle();
  await tester.tap(row.hitTestable());
  await tester.pumpAndSettle();
}
