#include "SpatialRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace {
constexpr float Pi = 3.14159265358979323846f;
constexpr float TwoPi = 2.0f * Pi;
constexpr float RingMs = 40.0f;
constexpr float LimitKnee = 0.75f;
constexpr float LimitCeiling = 0.98f;
constexpr float HeadRadiusM = 0.0875f;
constexpr float SpeedOfSoundMps = 343.0f;

enum class BiquadKind { LowShelf, Peak, HighShelf };

struct BiquadSpec {
    BiquadKind kind = BiquadKind::Peak;
    float freqHz = 1000.0f;
    float gainDb = 0.0f;
    float q = 0.707f;
};
struct ReflectionSpec {
    float delayMs = 0.0f;
    float gain = 0.0f;
    bool cross = false;
};
struct ProfileSpec {
    float angleDeg = 0.0f;
    std::array<BiquadSpec, 4> biquads{};
    int biquadCount = 0;
    std::array<ReflectionSpec, 4> reflections{};
    int reflectionCount = 0;
    float reflectionDampHz = 6000.0f;
    float wetMix = 0.0f;
    float bassCrossoverHz = 170.0f;
    float bassGainDb = 0.0f;
};

constexpr BiquadSpec peak(float freqHz, float gainDb, float q) {
    return {BiquadKind::Peak, freqHz, gainDb, q};
}
constexpr BiquadSpec highShelf(float freqHz, float gainDb, float q) {
    return {BiquadKind::HighShelf, freqHz, gainDb, q};
}
constexpr BiquadSpec lowShelf(float freqHz, float gainDb, float q) {
    return {BiquadKind::LowShelf, freqHz, gainDb, q};
}
constexpr ReflectionSpec reflection(float delayMs, float gain, bool cross) {
    return {delayMs, gain, cross};
}

// 三个 profile 的全部调校数据都在这里：角度、biquad 列表、早期反射抽头、
// 反射阻尼、湿声占比与低频管理参数。没有外部 IR 或厂商数据。
ProfileSpec specFor(SpatialRenderer::Profile profile) {
    ProfileSpec spec;
    switch (profile) {
    case SpatialRenderer::Profile::Apple:
        // 较干净、凝聚、适度宽度、高频清晰：30° 虚拟声源，短反射，高湿比但低染色。
        spec.angleDeg = 30.0f;
        spec.biquads = {peak(5600.0f, 2.0f, 1.0f), highShelf(10000.0f, 1.5f, 0.707f),
                        peak(8800.0f, -1.0f, 2.4f)};
        spec.biquadCount = 3;
        spec.reflections = {reflection(7.3f, 0.060f, false), reflection(11.1f, 0.042f, true)};
        spec.reflectionCount = 2;
        spec.reflectionDampHz = 6000.0f;
        spec.wetMix = 0.80f;
        spec.bassCrossoverHz = 170.0f;
        spec.bassGainDb = 1.0f;
        break;
    case SpatialRenderer::Profile::Sony:
        // 更宽、更厚、环境感更明显、低频更饱满：44° 虚拟声源，四条更响更长的反射。
        spec.angleDeg = 44.0f;
        spec.biquads = {lowShelf(140.0f, 2.0f, 0.707f), peak(2600.0f, 1.2f, 0.9f),
                        highShelf(9500.0f, 2.0f, 0.707f), peak(7200.0f, -1.8f, 1.8f)};
        spec.biquadCount = 4;
        spec.reflections = {reflection(9.7f, 0.120f, false), reflection(13.9f, 0.095f, true),
                            reflection(19.3f, 0.070f, false), reflection(27.1f, 0.050f, true)};
        spec.reflectionCount = 4;
        spec.reflectionDampHz = 3800.0f;
        spec.wetMix = 0.88f;
        spec.bassCrossoverHz = 150.0f;
        spec.bassGainDb = 2.5f;
        break;
    case SpatialRenderer::Profile::Studio:
        // 中性、最少染色、参考监听感：18° 小角度，2 条短反射，低湿比，无低频增益。
        spec.angleDeg = 18.0f;
        spec.biquads = {peak(6500.0f, 0.3f, 1.2f), highShelf(11500.0f, 0.5f, 0.707f)};
        spec.biquadCount = 2;
        spec.reflections = {reflection(5.3f, 0.035f, false), reflection(9.9f, 0.022f, true)};
        spec.reflectionCount = 2;
        spec.reflectionDampHz = 8000.0f;
        spec.wetMix = 0.62f;
        spec.bassCrossoverHz = 200.0f;
        spec.bassGainDb = 0.0f;
        break;
    case SpatialRenderer::Profile::Off:
        break;
    }
    return spec;
}

float woodworthItdMs(float angleDeg) {
    const float theta = angleDeg * Pi / 180.0f;
    return (HeadRadiusM / SpeedOfSoundMps) * (theta + std::sin(theta)) * 1000.0f;
}

float dbToGain(float db) {
    return std::pow(10.0f, db / 20.0f);
}

float onePoleAlpha(float frequency, float sampleRate) {
    return 1.0f - std::exp(-TwoPi * frequency / sampleRate);
}

struct BiquadCoeffs {
    float b0 = 1.0f;
    float b1 = 0.0f;
    float b2 = 0.0f;
    float a1 = 0.0f;
    float a2 = 0.0f;
};
struct BiquadState {
    float z1 = 0.0f;
    float z2 = 0.0f;
};

// RBJ Audio EQ Cookbook biquad（峰值 / 低架 / 高架），系数按 a0 归一化。
BiquadCoeffs biquadCoeffs(const BiquadSpec &spec, float sampleRate) {
    const float sr = std::max(sampleRate, 8000.0f);
    const float freq = std::clamp(spec.freqHz, 10.0f, sr * 0.45f);
    const float gain = std::clamp(spec.gainDb, -12.0f, 12.0f);
    const float q = std::max(spec.q, 0.1f);
    const float a = std::pow(10.0f, gain / 40.0f);
    const float w0 = TwoPi * freq / sr;
    const float cosW0 = std::cos(w0);
    const float sinW0 = std::sin(w0);
    const float alpha = sinW0 / (2.0f * q);

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a0 = 1.0f, a1 = 0.0f, a2 = 0.0f;
    switch (spec.kind) {
    case BiquadKind::Peak: {
        const float alphaA = alpha * a;
        const float alphaOverA = alpha / a;
        b0 = 1.0f + alphaA;
        b1 = -2.0f * cosW0;
        b2 = 1.0f - alphaA;
        a0 = 1.0f + alphaOverA;
        a1 = -2.0f * cosW0;
        a2 = 1.0f - alphaOverA;
        break;
    }
    case BiquadKind::LowShelf: {
        const float twoSqrtAAlpha = 2.0f * std::sqrt(a) * alpha;
        b0 = a * ((a + 1.0f) - (a - 1.0f) * cosW0 + twoSqrtAAlpha);
        b1 = 2.0f * a * ((a - 1.0f) - (a + 1.0f) * cosW0);
        b2 = a * ((a + 1.0f) - (a - 1.0f) * cosW0 - twoSqrtAAlpha);
        a0 = (a + 1.0f) + (a - 1.0f) * cosW0 + twoSqrtAAlpha;
        a1 = -2.0f * ((a - 1.0f) + (a + 1.0f) * cosW0);
        a2 = (a + 1.0f) + (a - 1.0f) * cosW0 - twoSqrtAAlpha;
        break;
    }
    case BiquadKind::HighShelf: {
        const float twoSqrtAAlpha = 2.0f * std::sqrt(a) * alpha;
        b0 = a * ((a + 1.0f) + (a - 1.0f) * cosW0 + twoSqrtAAlpha);
        b1 = -2.0f * a * ((a - 1.0f) + (a + 1.0f) * cosW0);
        b2 = a * ((a + 1.0f) + (a - 1.0f) * cosW0 - twoSqrtAAlpha);
        a0 = (a + 1.0f) - (a - 1.0f) * cosW0 + twoSqrtAAlpha;
        a1 = 2.0f * ((a - 1.0f) - (a + 1.0f) * cosW0);
        a2 = (a + 1.0f) - (a - 1.0f) * cosW0 - twoSqrtAAlpha;
        break;
    }
    }
    const float inv = 1.0f / a0;
    return {b0 * inv, b1 * inv, b2 * inv, a1 * inv, a2 * inv};
}

float applyBiquad(const BiquadCoeffs &c, BiquadState &state, float x) {
    // Transposed direct form II：与 Rust 端状态等价，便于逐样本确定性移植。
    const float y = c.b0 * x + state.z1;
    state.z1 = c.b1 * x - c.a1 * y + state.z2;
    state.z2 = c.b2 * x - c.a2 * y;
    return y;
}

struct Params {
    float itdSamples = 0.0f;
    float contraAlpha = 0.0f;
    float contraGain = 0.0f;
    float ipsiGain = 1.0f;
    float wetHighNorm = 1.0f;
    float bassAlpha = 0.0f;
    float bassGain = 1.0f;
    float reflectionDampAlpha = 0.0f;
    float wetMix = 0.0f;
    int biquadCount = 0;
    std::array<BiquadCoeffs, 4> biquads{};
    int reflectionCount = 0;
    std::array<float, 4> reflectionDelay{};
    std::array<float, 4> reflectionGain{};
    std::array<bool, 4> reflectionCross{};
};

Params makeParams(const ProfileSpec &spec, int sampleRate) {
    const float sr = std::max(float(sampleRate), 8000.0f);
    Params params;
    const float angle = std::max(spec.angleDeg, 0.0f);
    params.itdSamples = woodworthItdMs(angle) * 0.001f * sr;

    // 对侧耳：头影低通截止随角度下降（更偏侧 → 更暗、更弱），形成随频率变化的 ILD。
    const float contraCutoff =
        std::min(std::clamp(8500.0f - 125.0f * angle, 1500.0f, 12000.0f), sr * 0.45f);
    params.contraAlpha = onePoleAlpha(contraCutoff, sr);
    params.contraGain = dbToGain(-(2.0f + 0.07f * angle));
    params.ipsiGain = 1.0f;

    float reflectionSum = 0.0f;
    params.reflectionCount = std::min(spec.reflectionCount, 4);
    for (int i = 0; i < params.reflectionCount; ++i) {
        const auto &tap = spec.reflections[std::size_t(i)];
        params.reflectionDelay[std::size_t(i)] = std::max(tap.delayMs, 0.0f) * 0.001f * sr;
        params.reflectionGain[std::size_t(i)] = std::max(tap.gain, 0.0f);
        params.reflectionCross[std::size_t(i)] = tap.cross;
        reflectionSum += params.reflectionGain[std::size_t(i)];
    }

    params.biquadCount = std::min(spec.biquadCount, 4);
    for (int i = 0; i < params.biquadCount; ++i) {
        params.biquads[std::size_t(i)] = biquadCoeffs(spec.biquads[std::size_t(i)], sr);
    }
    // 直达+头影+反射的宽带增益归一化；低频管理支路单独计入，不乘这个归一化。
    params.wetHighNorm = 1.0f / (params.ipsiGain + params.contraGain + reflectionSum);
    params.bassAlpha = onePoleAlpha(std::clamp(spec.bassCrossoverHz, 20.0f, sr * 0.45f), sr);
    params.reflectionDampAlpha =
        onePoleAlpha(std::clamp(spec.reflectionDampHz, 500.0f, sr * 0.45f), sr);
    params.wetMix = std::clamp(spec.wetMix, 0.0f, 1.0f);
    params.bassGain = dbToGain(spec.bassGainDb);
    return params;
}

// 延迟线按 40 ms 名义长度向上取 2 的幂；实际容量 48 kHz 为 2048 帧、96 kHz 为 4096 帧。
int ringCapacity(int sampleRate) {
    const int frames = int(std::ceil(RingMs * 0.001f * float(std::max(sampleRate, 1)))) + 4;
    int capacity = 64;
    while (capacity < frames) {
        capacity <<= 1;
    }
    return capacity;
}

float readDelayed(const std::vector<float> &ring, int mask, int writeIndex, float delay) {
    const float clamped = std::max(delay, 0.0f);
    const int whole = int(clamped);
    const float fraction = clamped - float(whole);
    const int p0 = (writeIndex - whole) & mask;
    const int p1 = (p0 - 1) & mask;
    const float a = ring[std::size_t(p0)];
    const float b = ring[std::size_t(p1)];
    return a + (b - a) * fraction;
}

float softLimit(float sample) {
    if (!std::isfinite(sample)) {
        return 0.0f;
    }
    const float magnitude = std::abs(sample);
    if (magnitude <= LimitKnee) {
        return sample;
    }
    // 0.75 以下线性；以上软膝收敛到 0.98（tanh 渐近，不会超过 ceiling）。
    const float shaped =
        LimitKnee + (LimitCeiling - LimitKnee) *
                        std::tanh((magnitude - LimitKnee) / (LimitCeiling - LimitKnee));
    return std::copysign(shaped, sample);
}

} // namespace

struct SpatialRenderer::Impl {
    int sampleRate = 48000;
    Profile profile = Profile::Off;
    bool active = false;
    Params params;
    std::vector<float> ringL;
    std::vector<float> ringR;
    int capacity = 0;
    int mask = 0;
    int writeIndex = 0;
    // 每耳两级级联一阶低通 = 对侧头影；反射与低频管理各用一阶状态。
    std::array<float, 2> headL{0.0f, 0.0f};
    std::array<float, 2> headR{0.0f, 0.0f};
    float reflectionLpL = 0.0f;
    float reflectionLpR = 0.0f;
    float bassLpL = 0.0f;
    float bassLpR = 0.0f;
    std::array<BiquadState, 4> biquadL{};
    std::array<BiquadState, 4> biquadR{};

    void allocateRing(int frames) {
        capacity = frames;
        mask = frames - 1;
        ringL.assign(std::size_t(frames), 0.0f);
        ringR.assign(std::size_t(frames), 0.0f);
    }

    void resetState() {
        if (!ringL.empty()) {
            std::fill(ringL.begin(), ringL.end(), 0.0f);
        }
        if (!ringR.empty()) {
            std::fill(ringR.begin(), ringR.end(), 0.0f);
        }
        writeIndex = 0;
        headL = {0.0f, 0.0f};
        headR = {0.0f, 0.0f};
        reflectionLpL = reflectionLpR = 0.0f;
        bassLpL = bassLpR = 0.0f;
        biquadL = {};
        biquadR = {};
    }
};

SpatialRenderer::SpatialRenderer() : d(std::make_unique<Impl>()) {
}
SpatialRenderer::~SpatialRenderer() = default;
SpatialRenderer::SpatialRenderer(SpatialRenderer &&) noexcept = default;
SpatialRenderer &SpatialRenderer::operator=(SpatialRenderer &&) noexcept = default;

void SpatialRenderer::configure(int sampleRate, Profile profile) {
    if (sampleRate <= 0) {
        sampleRate = 48000;
    }
    auto &state = *d;
    state.sampleRate = sampleRate;
    state.profile = profile;
    if (profile == Profile::Off) {
        state.active = false;
        state.resetState();
        return;
    }
    state.params = makeParams(specFor(profile), sampleRate);
    const int capacity = ringCapacity(sampleRate);
    if (state.capacity != capacity) {
        state.allocateRing(capacity);
    }
    state.active = true;
    state.resetState();
}

void SpatialRenderer::setProfile(Profile profile) {
    auto &state = *d;
    state.profile = profile;
    if (profile == Profile::Off) {
        state.active = false;
        state.resetState();
        return;
    }
    state.params = makeParams(specFor(profile), state.sampleRate);
    const int capacity = ringCapacity(state.sampleRate);
    if (state.capacity != capacity) {
        state.allocateRing(capacity);
    }
    state.active = true;
    state.resetState();
}

void SpatialRenderer::rebindSampleRate(int sampleRate) {
    if (sampleRate <= 0) {
        sampleRate = 48000;
    }
    auto &state = *d;
    state.sampleRate = sampleRate;
    if (state.profile != Profile::Off) {
        state.params = makeParams(specFor(state.profile), sampleRate);
        const int capacity = ringCapacity(sampleRate);
        if (state.capacity != capacity) {
            state.allocateRing(capacity);
        }
        state.active = true;
    }
    state.resetState();
}

void SpatialRenderer::deactivate() {
    auto &state = *d;
    state.active = false;
    state.resetState();
}

void SpatialRenderer::reset() {
    d->resetState();
}

SpatialRenderer::Profile SpatialRenderer::profile() const {
    return d->profile;
}

bool SpatialRenderer::active() const {
    return d->active;
}

int SpatialRenderer::sampleRate() const {
    return d->sampleRate;
}

float SpatialRenderer::itdSamples() const {
    return d->params.itdSamples;
}

SpatialRenderer::Profile SpatialRenderer::profileFromKey(const QString &key) {
    const QString normalized = key.trimmed().toLower();
    if (normalized == QLatin1String("apple") || normalized == QLatin1String("4")) {
        return Profile::Apple;
    }
    if (normalized == QLatin1String("sony") || normalized == QLatin1String("5")) {
        return Profile::Sony;
    }
    if (normalized == QLatin1String("studio") || normalized == QLatin1String("6")) {
        return Profile::Studio;
    }
    return Profile::Off;
}

QString SpatialRenderer::keyForProfile(Profile profile) {
    switch (profile) {
    case Profile::Apple:
        return QStringLiteral("apple");
    case Profile::Sony:
        return QStringLiteral("sony");
    case Profile::Studio:
        return QStringLiteral("studio");
    case Profile::Off:
        break;
    }
    return QStringLiteral("off");
}

void SpatialRenderer::process(float *interleavedStereo, int frames) {
    auto &s = *d;
    if (!s.active || frames <= 0 || interleavedStereo == nullptr) {
        return;
    }
    const Params &params = s.params;
    std::vector<float> &ringL = s.ringL;
    std::vector<float> &ringR = s.ringR;
    const int mask = s.mask;
    int writeIndex = s.writeIndex;

    // 处理期间把状态放进局部变量，循环结束再写回；避免逐样本访问 Impl 成员。
    std::array<float, 2> headL = s.headL;
    std::array<float, 2> headR = s.headR;
    float reflectionLpL = s.reflectionLpL;
    float reflectionLpR = s.reflectionLpR;
    float bassLpL = s.bassLpL;
    float bassLpR = s.bassLpR;
    std::array<BiquadState, 4> biquadL = s.biquadL;
    std::array<BiquadState, 4> biquadR = s.biquadR;
    const float dryMix = 1.0f - params.wetMix;

    for (int frame = 0; frame < frames; ++frame) {
        const float inL = interleavedStereo[frame * 2];
        const float inR = interleavedStereo[frame * 2 + 1];

        // 低频管理：单声道低通支路（无方向性），保持低频饱满且不因 ITD 相位抵消。
        bassLpL += params.bassAlpha * (inL - bassLpL);
        bassLpR += params.bassAlpha * (inR - bassLpR);
        const float highL = inL - bassLpL;
        const float highR = inR - bassLpR;
        const float bass = 0.5f * (bassLpL + bassLpR) * params.bassGain;

        ringL[std::size_t(writeIndex)] = highL;
        ringR[std::size_t(writeIndex)] = highR;

        // ITD：对侧耳读取高频支路的木球头模型延迟（线性插值分数延迟）。
        const float contraL = readDelayed(ringR, mask, writeIndex, params.itdSamples);
        const float contraR = readDelayed(ringL, mask, writeIndex, params.itdSamples);
        headL[0] += params.contraAlpha * (contraL - headL[0]);
        headL[1] += params.contraAlpha * (headL[0] - headL[1]);
        headR[0] += params.contraAlpha * (contraR - headR[0]);
        headR[1] += params.contraAlpha * (headR[0] - headR[1]);

        // ILD + 头影：同侧直达（0 dB）与对侧衰减/低通后的延迟信号相加。
        float earL = params.ipsiGain * highL + params.contraGain * headL[1];
        float earR = params.ipsiGain * highR + params.contraGain * headR[1];

        // 早期反射：按 profile 的抽头读取高频延迟线；交叉抽头产生对侧扩散感。
        float reflL = 0.0f;
        float reflR = 0.0f;
        for (int tap = 0; tap < params.reflectionCount; ++tap) {
            const auto index = std::size_t(tap);
            const float delay = params.reflectionDelay[index];
            const float gain = params.reflectionGain[index];
            if (params.reflectionCross[index]) {
                reflL += gain * readDelayed(ringR, mask, writeIndex, delay);
                reflR += gain * readDelayed(ringL, mask, writeIndex, delay);
            } else {
                reflL += gain * readDelayed(ringL, mask, writeIndex, delay);
                reflR += gain * readDelayed(ringR, mask, writeIndex, delay);
            }
        }
        // 反射整体做一阶阻尼低通（Sony 更暗、更长），再加入对应耳。
        reflectionLpL += params.reflectionDampAlpha * (reflL - reflectionLpL);
        reflectionLpR += params.reflectionDampAlpha * (reflR - reflectionLpR);
        earL += reflectionLpL;
        earR += reflectionLpR;

        // pinna/耳道高频染色：profile 专属 biquad 链（峰值/高架/低架）。
        for (int stage = 0; stage < params.biquadCount; ++stage) {
            const auto index = std::size_t(stage);
            earL = applyBiquad(params.biquads[index], biquadL[index], earL);
            earR = applyBiquad(params.biquads[index], biquadR[index], earR);
        }

        // 干湿混合：高频空间支路按直达+头影+反射之和归一化，低频支路独立相加。
        const float wetL = earL * params.wetHighNorm + bass;
        const float wetR = earR * params.wetHighNorm + bass;
        interleavedStereo[frame * 2] = softLimit(inL * dryMix + wetL * params.wetMix);
        interleavedStereo[frame * 2 + 1] = softLimit(inR * dryMix + wetR * params.wetMix);

        writeIndex = (writeIndex + 1) & mask;
    }

    s.writeIndex = writeIndex;
    s.headL = headL;
    s.headR = headR;
    s.reflectionLpL = reflectionLpL;
    s.reflectionLpR = reflectionLpR;
    s.bassLpL = bassLpL;
    s.bassLpR = bassLpR;
    s.biquadL = biquadL;
    s.biquadR = biquadR;
}
