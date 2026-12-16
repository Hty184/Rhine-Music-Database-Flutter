// lite_audio_fx_section.dart - 区块索引: [fx-section] [fx-slider] [spatial-renderer-card]
// 空间渲染器、空间/时间 FX 与卷积 IR 区：crossfeed 风格、混响网络参数与脉冲响应文件装载。

import 'dart:async';

import 'package:flutter/material.dart';

import '../../app/lite_theme.dart';
import '../../widgets/lite_controls.dart';
import '../lite_audio_link.dart';
import '../lite_audio_models.dart';
import '../lite_audio_ports.dart';
import '../widgets/lite_audio_controls.dart';
import 'lite_audio_settings_format.dart';

// [fx-section]
class LiteFxSection extends StatelessWidget {
  const LiteFxSection({
    required this.link,
    required this.config,
    super.key,
  });

  final LiteAudioLink link;
  final LiteAudioConfig config;

  // 选择 IR 文件后立即启用卷积并写入路径；解码在原生侧异步完成，
  // 失败时保留上一份 IR，不改 UI 状态。
  Future<void> _editIr(BuildContext context) async {
    final LiteIrFileSelection? picked = await MethodChannelLiteAudio()
        .pickIrFile();
    if (picked == null) return;
    await link.update(
      config.copyWith(
        convolver: config.convolver.copyWith(
          enabled: true,
          path: picked.path,
          displayName: picked.name,
        ),
      ),
    );
    await link.flush();
  }

  @override
  Widget build(BuildContext context) {
    final LiteFxConfig fx = config.fx;
    final LiteConvolverConfig convolver = config.convolver;
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      children: <Widget>[
        const LiteAudioSectionHeading(
          index: 'SR',
          title: '空间渲染器',
          caption: 'SPATIAL RENDERER',
        ),
        LiteSpatialRendererCard(
          renderer: config.spatialRenderer,
          onSelected: (LiteSpatialRenderer renderer) => unawaited(
            link.update(config.copyWith(spatialRenderer: renderer)),
          ),
        ),
        LiteAudioSectionHeading(
          index: 'FX',
          title: '效果',
          caption: 'SPATIAL & TIME',
          action: LiteTerminalButton(
            label: '重置',
            onPressed: () => unawaited(() async {
              await link.update(config.copyWith(fx: const LiteFxConfig()));
              await link.flush();
            }()),
          ),
        ),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 20),
          child: LiteSurfaceCard(
            child: Column(
              children: <Widget>[
                LiteAudioToggleRow(
                  key: const ValueKey<String>('lite-fx-toggle'),
                  title: '启用 FX',
                  subtitle: 'CREATIVE FX',
                  value: fx.enabled,
                  onChanged: (bool value) => unawaited(
                    link.update(
                      config.copyWith(fx: fx.copyWith(enabled: value)),
                    ),
                  ),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-balance'),
                  link: link,
                  config: config,
                  title: '平衡',
                  valueLabel: formatBalance(fx.balance),
                  value: fx.balance,
                  min: -1,
                  max: 1,
                  divisions: 40,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(balance: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-tempo'),
                  link: link,
                  config: config,
                  title: '速度',
                  valueLabel: '${fx.tempo.toStringAsFixed(2)}x',
                  value: fx.tempo,
                  min: .5,
                  max: 2,
                  divisions: 60,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(tempo: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-damp'),
                  link: link,
                  config: config,
                  title: '阻尼',
                  valueLabel: formatPercent(fx.damp),
                  value: fx.damp,
                  min: 0,
                  max: 1,
                  divisions: 40,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(damp: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-filter'),
                  link: link,
                  config: config,
                  title: '滤波',
                  valueLabel: formatFrequency(fx.filterHz.round()),
                  value: fx.filterHz,
                  min: 200,
                  max: 18000,
                  divisions: 71,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(filterHz: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-delay'),
                  link: link,
                  config: config,
                  title: '延迟',
                  valueLabel: '${fx.delayMs.round()} ms',
                  value: fx.delayMs,
                  min: 10,
                  max: 1600,
                  divisions: 159,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(delayMs: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-size'),
                  link: link,
                  config: config,
                  title: '空间',
                  valueLabel: formatPercent(fx.size),
                  value: fx.size,
                  min: 0,
                  max: 1,
                  divisions: 40,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(size: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-mix'),
                  link: link,
                  config: config,
                  title: '混合',
                  valueLabel: formatPercent(fx.mix),
                  value: fx.mix,
                  min: 0,
                  max: 1,
                  divisions: 40,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(mix: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-feedback'),
                  link: link,
                  config: config,
                  title: '反馈',
                  valueLabel: formatPercent(fx.feedback),
                  value: fx.feedback,
                  min: 0,
                  max: .95,
                  divisions: 38,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(feedback: value),
                ),
                LiteFxSlider(
                  key: const ValueKey<String>('lite-fx-width'),
                  link: link,
                  config: config,
                  title: '宽度',
                  valueLabel: formatWidth(fx.width),
                  value: fx.width,
                  min: 0,
                  max: 2,
                  divisions: 40,
                  enabled: fx.enabled,
                  onValue: (double value) => fx.copyWith(width: value),
                ),
              ],
            ),
          ),
        ),
        const LiteSectionHeading(
          index: 'CV',
          title: '卷积脉冲响应',
          caption: 'CONVOLUTION / INTERFACE',
        ),
        Padding(
          padding: const EdgeInsets.symmetric(horizontal: 20),
          child: LiteSurfaceCard(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.stretch,
              children: <Widget>[
                LiteAudioToggleRow(
                  key: const ValueKey<String>('lite-convolver-toggle'),
                  title: '启用卷积',
                  subtitle: 'IMPULSE RESPONSE',
                  value: convolver.enabled,
                  onChanged: (bool value) => unawaited(
                    link.update(
                      config.copyWith(
                        convolver: convolver.copyWith(enabled: value),
                      ),
                    ),
                  ),
                ),
                const SizedBox(height: 12),
                Row(
                  children: <Widget>[
                    Expanded(
                      child: Column(
                        crossAxisAlignment: CrossAxisAlignment.start,
                        children: <Widget>[
                          Text(
                            convolver.displayName.isEmpty
                                ? '尚未选择 IR'
                                : convolver.displayName,
                            style: TextStyle(
                              color: LitePalette.of(context).ink,
                              fontSize: 12,
                              fontWeight: FontWeight.w600,
                            ),
                          ),
                          const SizedBox(height: 3),
                          Text(
                            convolver.path.isEmpty ? '未选择文件' : convolver.path,
                            maxLines: 1,
                            overflow: TextOverflow.ellipsis,
                            style: TextStyle(
                              color: LitePalette.of(context).muted,
                              fontSize: 9,
                            ),
                          ),
                        ],
                      ),
                    ),
                    const SizedBox(width: 10),
                    LiteTerminalButton(
                      key: const ValueKey<String>('lite-convolver-path'),
                      label: '选择 IR',
                      onPressed: () => unawaited(_editIr(context)),
                    ),
                    if (convolver.path.isNotEmpty) ...<Widget>[
                      const SizedBox(width: 8),
                      LiteTerminalButton(
                        key: const ValueKey<String>('lite-convolver-clear'),
                        label: '清除',
                        onPressed: () => unawaited(() async {
                          await link.update(
                            config.copyWith(
                              convolver: convolver.copyWith(
                                enabled: false,
                                path: '',
                                displayName: '',
                              ),
                            ),
                          );
                          await link.flush();
                        }()),
                      ),
                    ],
                  ],
                ),
                const SizedBox(height: 12),
                LiteAudioSliderRow(
                  key: const ValueKey<String>('lite-convolver-mix'),
                  title: '混合',
                  valueLabel: formatPercent(convolver.mix),
                  value: convolver.mix,
                  min: 0,
                  max: 1,
                  divisions: 40,
                  onChanged: convolver.enabled
                      ? (double value) => unawaited(
                          link.update(
                            config.copyWith(
                              convolver: convolver.copyWith(mix: value),
                            ),
                          ),
                        )
                      : null,
                  onChangeEnd: (_) => unawaited(link.flush()),
                ),
              ],
            ),
          ),
        ),
      ],
    );
  }
}

// [fx-slider]
/// FX 参数滑条：onValue 只返回补丁后的 LiteFxConfig，
/// 更新与 flush 统一在此收口，调用处不重复处理持久化。
class LiteFxSlider extends StatelessWidget {
  const LiteFxSlider({
    required this.link,
    required this.config,
    required this.title,
    required this.valueLabel,
    required this.value,
    required this.min,
    required this.max,
    required this.divisions,
    required this.enabled,
    required this.onValue,
    super.key,
  });

  final LiteAudioLink link;
  final LiteAudioConfig config;
  final String title;
  final String valueLabel;
  final double value;
  final double min;
  final double max;
  final int divisions;
  final bool enabled;
  final LiteFxConfig Function(double value) onValue;

  @override
  Widget build(BuildContext context) => LiteAudioSliderRow(
    title: title,
    valueLabel: valueLabel,
    value: value,
    min: min,
    max: max,
    divisions: divisions,
    onChanged: enabled
        ? (double value) =>
              unawaited(link.update(config.copyWith(fx: onValue(value))))
        : null,
    onChangeEnd: (_) => unawaited(link.flush()),
  );
}

// [spatial-renderer-card]
/// 空间渲染器选择卡：Off / Apple 风格 / Sony 风格 / Studio 中性。
/// 独立于「效果」FX 开关，选中后由 Flick crossfeed 级别 0/4/5/6 实现。
class LiteSpatialRendererCard extends StatelessWidget {
  const LiteSpatialRendererCard({
    required this.renderer,
    required this.onSelected,
    super.key,
  });

  final LiteSpatialRenderer renderer;
  final ValueChanged<LiteSpatialRenderer> onSelected;

  static const List<List<LiteSpatialRenderer>> _rows =
      <List<LiteSpatialRenderer>>[
        <LiteSpatialRenderer>[
          LiteSpatialRenderer.off,
          LiteSpatialRenderer.apple,
        ],
        <LiteSpatialRenderer>[
          LiteSpatialRenderer.sony,
          LiteSpatialRenderer.studio,
        ],
      ];

  @override
  Widget build(BuildContext context) {
    final LitePalette palette = LitePalette.of(context);
    return Padding(
      padding: const EdgeInsets.symmetric(horizontal: 20),
      child: LiteSurfaceCard(
        accent: renderer.isEnabled,
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: <Widget>[
            for (int row = 0; row < _rows.length; row++) ...<Widget>[
              if (row > 0) const SizedBox(height: 8),
              IntrinsicHeight(
                child: Row(
                  crossAxisAlignment: CrossAxisAlignment.stretch,
                  children: <Widget>[
                    for (
                      int column = 0;
                      column < _rows[row].length;
                      column++
                    ) ...<Widget>[
                      if (column > 0) const SizedBox(width: 8),
                      Expanded(
                        child: _LiteSpatialRendererOption(
                          key: ValueKey<String>(
                            'lite-spatial-renderer-${_rows[row][column].name}',
                          ),
                          renderer: _rows[row][column],
                          selected: renderer == _rows[row][column],
                          onTap: () => onSelected(_rows[row][column]),
                        ),
                      ),
                    ],
                  ],
                ),
              ),
            ],
            const SizedBox(height: 10),
            Text(
              '以下为风格化 HRTF 模拟，并非 Apple 或 Sony 官方渲染器/算法，不含厂商闭源数据。',
              style: TextStyle(color: palette.muted, fontSize: 9, height: 1.5),
            ),
            const SizedBox(height: 4),
            Text(
              'Bit-perfect / 原始流模式会旁路空间渲染器，以保证逐位输出。',
              style: TextStyle(color: palette.muted, fontSize: 9, height: 1.5),
            ),
          ],
        ),
      ),
    );
  }
}

class _LiteSpatialRendererOption extends StatelessWidget {
  const _LiteSpatialRendererOption({
    required this.renderer,
    required this.selected,
    required this.onTap,
    super.key,
  });

  final LiteSpatialRenderer renderer;
  final bool selected;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    final LitePalette palette = LitePalette.of(context);
    return Semantics(
      button: true,
      selected: selected,
      inMutuallyExclusiveGroup: true,
      label: '空间渲染器 ${renderer.label}，${renderer.description}',
      excludeSemantics: true,
      child: InkWell(
        onTap: onTap,
        child: Container(
          constraints: const BoxConstraints(minHeight: 62),
          padding: const EdgeInsets.all(10),
          decoration: BoxDecoration(
            color: selected ? palette.paper : Colors.transparent,
            border: Border.all(
              color: selected ? LitePalette.amber : palette.line,
              width: selected ? 1.4 : .7,
            ),
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            mainAxisAlignment: MainAxisAlignment.center,
            children: <Widget>[
              Row(
                children: <Widget>[
                  Expanded(
                    child: Text(
                      renderer.label,
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: TextStyle(
                        color: palette.ink,
                        fontSize: 12,
                        fontWeight: selected
                            ? FontWeight.w700
                            : FontWeight.w600,
                      ),
                    ),
                  ),
                  const SizedBox(width: 4),
                  Container(
                    padding: const EdgeInsets.symmetric(
                      horizontal: 5,
                      vertical: 2,
                    ),
                    color: selected ? LitePalette.amber : palette.paper,
                    child: Text(
                      selected ? '已选' : 'LEVEL ${renderer.code}',
                      style: TextStyle(
                        color: selected ? palette.paper : palette.muted,
                        fontSize: 8,
                        fontWeight: FontWeight.w700,
                        letterSpacing: .3,
                      ),
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 5),
              Text(
                renderer.description,
                maxLines: 2,
                overflow: TextOverflow.ellipsis,
                style: TextStyle(color: palette.muted, fontSize: 9, height: 1.4),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
