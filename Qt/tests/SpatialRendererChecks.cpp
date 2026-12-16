// SpatialRenderer 的无设备单元回归：与 Rust 端 spatial.rs 的测试一一对应。
#include "SpatialRenderer.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <utility>
#include <vector>

namespace {
constexpr int SR = 48000;
constexpr float Pi = 3.14159265358979323846f;
constexpr float Tau = 2.0f * Pi;
using Profile = SpatialRenderer::Profile;
const std::array<Profile, 3> Profiles{Profile::Apple, Profile::Sony, Profile::Studio};

bool check(bool condition, const char *message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
    }
    return condition;
}

std::vector<float> stereo_tone(int frames, float leftHz, float rightHz, float amp) {
    std::vector<float> buffer(std::size_t(frames) * 2, 0.0f);
    for (int frame = 0; frame < frames; ++frame) {
        const float t = float(frame) / float(SR);
        buffer[std::size_t(frame) * 2] = amp * std::sin(Tau * leftHz * t);
        buffer[std::size_t(frame) * 2 + 1] = amp * std::sin(Tau * rightHz * t + 0.4f);
    }
    return buffer;
}

std::vector<float> render(Profile profile, const std::vector<float> &input) {
    SpatialRenderer renderer;
    renderer.configure(SR, profile);
    std::vector<float> buffer = input;
    renderer.process(buffer.data(), int(buffer.size() / 2));
    return buffer;
}

float rms(const std::vector<float> &buffer) {
    double sum = 0.0;
    for (const float sample : buffer) {
        sum += double(sample) * double(sample);
    }
    return float(std::sqrt(sum / double(std::max<std::size_t>(buffer.size(), 1))));
}

float rms_diff(const std::vector<float> &a, const std::vector<float> &b) {
    std::vector<float> diff;
    const auto size = std::min(a.size(), b.size());
    diff.reserve(size);
    for (std::size_t i = 0; i < size; ++i) {
        diff.push_back(a[i] - b[i]);
    }
    return rms(diff);
}

float max_abs_diff(const std::vector<float> &a, const std::vector<float> &b) {
    float maximum = 0.0f;
    const auto size = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < size; ++i) {
        maximum = std::max(maximum, std::abs(a[i] - b[i]));
    }
    return maximum;
}

float itd_samples(float angleDeg) {
    const float theta = angleDeg * Pi / 180.0f;
    const float ms = (0.0875f / 343.0f) * (theta + std::sin(theta)) * 1000.0f;
    return ms * 0.001f * float(SR);
}

bool mapping_checks() {
    bool ok = true;
    ok &= check(SpatialRenderer::profileFromKey("off") == Profile::Off, "off key maps to Off");
    ok &= check(SpatialRenderer::profileFromKey("apple") == Profile::Apple, "apple key maps to Apple");
    ok &= check(SpatialRenderer::profileFromKey("sony") == Profile::Sony, "sony key maps to Sony");
    ok &= check(SpatialRenderer::profileFromKey("studio") == Profile::Studio,
                "studio key maps to Studio");
    ok &= check(SpatialRenderer::profileFromKey(" APPLE ") == Profile::Apple,
                "key matching is trimmed and case-insensitive");
    ok &= check(SpatialRenderer::profileFromKey("bogus") == Profile::Off,
                "unknown key falls back to Off");
    for (const auto profile : Profiles) {
        ok &= check(SpatialRenderer::profileFromKey(SpatialRenderer::keyForProfile(profile)) == profile,
                    "key round-trips");
    }
    ok &= check(SpatialRenderer::keyForProfile(Profile::Off) == "off", "Off key is off");
    SpatialRenderer renderer;
    ok &= check(!renderer.active() && renderer.profile() == Profile::Off,
                "default renderer is inactive Off");
    renderer.configure(48000, Profile::Apple);
    ok &= check(renderer.active() && renderer.sampleRate() == 48000 &&
                    renderer.profile() == Profile::Apple,
                "configure activates the requested profile");
    renderer.configure(48000, Profile::Off);
    ok &= check(!renderer.active() && renderer.profile() == Profile::Off,
                "configure(Off) deactivates the renderer");
    return ok;
}

bool passthrough_checks() {
    bool ok = true;
    const std::vector<float> input{0.1f, -0.2f, 0.3f, 0.4f, -0.5f, 0.6f};
    SpatialRenderer inactive;
    std::vector<float> output = input;
    inactive.process(output.data(), int(output.size() / 2));
    ok &= check(output == input, "inactive renderer must leave the buffer untouched");

    SpatialRenderer renderer;
    renderer.configure(SR, Profile::Apple);
    std::vector<float> loud = stereo_tone(1024, 440.0f, 660.0f, 0.7f);
    renderer.process(loud.data(), 1024);
    renderer.deactivate();
    ok &= check(!renderer.active(), "deactivate clears the active flag");
    output = input;
    renderer.process(output.data(), int(output.size() / 2));
    ok &= check(output == input, "deactivated renderer must pass the buffer through unchanged");
    return ok;
}

bool silence_checks() {
    bool ok = true;
    for (const auto profile : Profiles) {
        SpatialRenderer renderer;
        renderer.configure(SR, profile);
        std::vector<float> silence(8192, 0.0f);
        renderer.process(silence.data(), 4096);
        ok &= check(std::all_of(silence.begin(), silence.end(), [](float x) { return x == 0.0f; }),
                    "silent input must stay exactly silent for every profile");
    }
    return ok;
}

bool hot_signal_checks() {
    bool ok = true;
    const int frames = SR;
    std::vector<float> input(std::size_t(frames) * 2, 0.0f);
    for (int frame = 0; frame < frames; ++frame) {
        const float t = float(frame) / float(SR);
        input[std::size_t(frame) * 2] = 0.95f * std::sin(Tau * 997.0f * t);
        input[std::size_t(frame) * 2 + 1] =
            0.95f * std::sin(Tau * 1511.0f * t + 0.4f) + 0.05f * std::sin(Tau * 83.0f * t);
    }
    for (const auto profile : Profiles) {
        std::vector<float> buffer = input;
        SpatialRenderer renderer;
        renderer.configure(SR, profile);
        renderer.process(buffer.data(), frames);
        bool finite = true;
        float peak = 0.0f;
        for (const float sample : buffer) {
            finite &= std::isfinite(sample);
            peak = std::max(peak, std::abs(sample));
        }
        ok &= check(finite, "hot stereo signal stays finite");
        ok &= check(peak <= 0.98f + 1e-6f, "hot stereo signal stays under the soft limiter ceiling");
        const float level = rms(buffer);
        ok &= check(level >= 0.05f && level <= 1.0f, "hot stereo output RMS stays in a sane range");
    }
    return ok;
}

bool distinguishable_checks() {
    bool ok = true;
    const auto input = stereo_tone(8192, 440.0f, 660.0f, 0.35f);
    const auto apple = render(Profile::Apple, input);
    const auto sony = render(Profile::Sony, input);
    const auto studio = render(Profile::Studio, input);
    ok &= check(rms_diff(apple, sony) > 0.01f, "Apple and Sony outputs are too similar");
    ok &= check(rms_diff(apple, studio) > 0.005f, "Apple and Studio outputs are too similar");
    ok &= check(rms_diff(sony, studio) > 0.01f, "Sony and Studio outputs are too similar");
    const float inputLevel = rms(input);
    for (const auto *output : {&apple, &sony, &studio}) {
        const float ratio = rms(*output) / inputLevel;
        ok &= check(ratio >= 0.5f && ratio <= 1.5f, "profile RMS stays close to the input level");
    }
    return ok;
}

bool channel_symmetry_checks() {
    bool ok = true;
    for (const auto profile : Profiles) {
        auto mono = stereo_tone(4096, 523.25f, 523.25f, 0.4f);
        for (std::size_t frame = 0; frame < mono.size() / 2; ++frame) {
            mono[frame * 2 + 1] = mono[frame * 2];
        }
        SpatialRenderer renderer;
        renderer.configure(SR, profile);
        renderer.process(mono.data(), 4096);
        for (std::size_t frame = 0; frame < mono.size() / 2 && ok; ++frame) {
            ok &= check(std::abs(mono[frame * 2] - mono[frame * 2 + 1]) <= 1e-6f,
                        "mono input must produce identical left and right output");
        }
    }

    std::vector<float> left(4096 * 2, 0.0f);
    for (int frame = 0; frame < 4096; ++frame) {
        const float t = float(frame) / float(SR);
        left[std::size_t(frame) * 2] = 0.4f * std::sin(Tau * 440.0f * t);
        left[std::size_t(frame) * 2 + 1] = 0.25f * std::sin(Tau * 1320.0f * t + 0.7f) + 0.05f;
    }
    std::vector<float> swapped = left;
    for (std::size_t frame = 0; frame < swapped.size() / 2; ++frame) {
        std::swap(swapped[frame * 2], swapped[frame * 2 + 1]);
    }
    for (const auto profile : Profiles) {
        const auto outLeftRight = render(profile, left);
        const auto outRightLeft = render(profile, swapped);
        for (std::size_t frame = 0; frame < outLeftRight.size() / 2 && ok; ++frame) {
            ok &= check(std::abs(outLeftRight[frame * 2] - outRightLeft[frame * 2 + 1]) <= 1e-6f &&
                            std::abs(outLeftRight[frame * 2 + 1] - outRightLeft[frame * 2]) <= 1e-6f,
                        "swapping left/right input must swap the output channels");
        }
    }
    return ok;
}

bool impulse_itd_checks() {
    bool ok = true;
    constexpr int frames = 2048;
    std::vector<float> input(std::size_t(frames) * 2, 0.0f);
    input[0] = 1.0f; // left only

    struct Case {
        Profile profile;
        int minimumItd;
    };
    const std::array<Case, 3> cases{{{Profile::Studio, 6}, {Profile::Apple, 11}, {Profile::Sony, 16}}};
    std::array<int, 3> onsets{};
    for (std::size_t index = 0; index < cases.size(); ++index) {
        SpatialRenderer renderer;
        renderer.configure(SR, cases[index].profile);
        const int expectedDelay = int(std::floor(renderer.itdSamples()));
        std::vector<float> output = input;
        renderer.process(output.data(), frames);
        int firstLeft = -1;
        int firstRight = -1;
        float leftPeak = 0.0f;
        float rightPeak = 0.0f;
        for (int frame = 0; frame < frames; ++frame) {
            const float l = output[std::size_t(frame) * 2];
            const float r = output[std::size_t(frame) * 2 + 1];
            if (firstLeft < 0 && std::abs(l) > 0.0f) {
                firstLeft = frame;
            }
            if (firstRight < 0 && std::abs(r) > 0.02f) {
                firstRight = frame;
            }
            leftPeak = std::max(leftPeak, std::abs(l));
            rightPeak = std::max(rightPeak, std::abs(r));
        }
        ok &= check(firstLeft == 0, "direct path must arrive immediately on the left ear");
        ok &= check(firstRight >= 0 && std::abs(firstRight - expectedDelay) <= 1,
                    "contralateral onset should match floor(ITD) within one sample");
        ok &= check(firstRight >= cases[index].minimumItd, "ITD is too short for the profile");
        ok &= check(leftPeak > 0.0f && leftPeak > rightPeak, "impulse ILD missing (left should be louder)");
        onsets[index] = firstRight;
    }
    ok &= check(onsets[0] < onsets[1] && onsets[1] < onsets[2],
                "ITD onset must grow Studio < Apple < Sony");
    return ok;
}

bool width_checks() {
    bool ok = true;
    auto itd = [](Profile profile) {
        SpatialRenderer renderer;
        renderer.configure(SR, profile);
        return renderer.itdSamples();
    };
    ok &= check(itd(Profile::Sony) > itd(Profile::Apple), "Sony ITD must exceed Apple");
    ok &= check(itd(Profile::Apple) > itd(Profile::Studio), "Apple ITD must exceed Studio");

    constexpr int frames = 4096;
    std::vector<float> input(std::size_t(frames) * 2, 0.0f);
    input[0] = 0.5f;
    input[1] = 0.5f;
    auto tailEnergy = [&input](Profile profile) {
        const auto output = render(profile, input);
        double energy = 0.0;
        for (int frame = 96; frame < frames; ++frame) {
            const float l = output[std::size_t(frame) * 2];
            const float r = output[std::size_t(frame) * 2 + 1];
            energy += double(l) * double(l) + double(r) * double(r);
        }
        return energy;
    };
    const double apple = tailEnergy(Profile::Apple);
    const double sony = tailEnergy(Profile::Sony);
    const double studio = tailEnergy(Profile::Studio);
    ok &= check(sony > apple, "Sony reflection tail should exceed Apple");
    ok &= check(apple > studio, "Apple reflection tail should exceed Studio");
    return ok;
}

bool bass_checks() {
    bool ok = true;
    constexpr int frames = SR / 2;
    std::vector<float> input(std::size_t(frames) * 2, 0.0f);
    for (int frame = 0; frame < frames; ++frame) {
        const float s = 0.25f * std::sin(Tau * 70.0f * float(frame) / float(SR));
        input[std::size_t(frame) * 2] = s;
        input[std::size_t(frame) * 2 + 1] = s;
    }
    auto steadyRms = [&input](Profile profile) {
        const auto output = render(profile, input);
        std::vector<float> tail(output.begin() + std::ptrdiff_t(output.size() / 2), output.end());
        return rms(tail);
    };
    const float apple = steadyRms(Profile::Apple);
    const float sony = steadyRms(Profile::Sony);
    const float studio = steadyRms(Profile::Studio);
    ok &= check(sony > apple * 1.05f, "Sony low end should be fuller than Apple by >5%");
    ok &= check(apple > studio * 1.02f, "Apple low end should be fuller than Studio by >2%");
    return ok;
}

bool rebind_checks() {
    bool ok = true;
    SpatialRenderer renderer;
    renderer.configure(48000, Profile::Sony);
    const float oldItd = renderer.itdSamples();

    std::vector<float> loud(2048 * 2, 0.9f);
    renderer.process(loud.data(), 2048);

    renderer.rebindSampleRate(96000);
    ok &= check(renderer.active() && renderer.profile() == Profile::Sony,
                "rebind keeps profile and active state");
    ok &= check(renderer.sampleRate() == 96000, "rebind updates the sample rate");
    const float newItd = renderer.itdSamples();
    ok &= check(std::abs(newItd / oldItd - 2.0f) < 1e-3f, "ITD must scale with sample rate");

    std::vector<float> input96(4096 * 2, 0.0f);
    for (int frame = 0; frame < 4096; ++frame) {
        const float t = float(frame) / 96000.0f;
        input96[std::size_t(frame) * 2] = 0.35f * std::sin(Tau * 440.0f * t);
        input96[std::size_t(frame) * 2 + 1] = 0.3f * std::sin(Tau * 660.0f * t + 0.4f);
    }
    std::vector<float> rebound = input96;
    renderer.process(rebound.data(), 4096);

    SpatialRenderer fresh;
    fresh.configure(96000, Profile::Sony);
    std::vector<float> expected = input96;
    fresh.process(expected.data(), 4096);
    ok &= check(max_abs_diff(rebound, expected) <= 1e-6f,
                "rebind must reset and recompute cleanly (matches fresh 96 kHz renderer)");

    // 44.1 kHz 与 48 kHz 的延迟线容量同为 2048 帧；rebind 仍要重算系数并重置状态。
    renderer.rebindSampleRate(44100);
    SpatialRenderer fresh44;
    fresh44.configure(44100, Profile::Sony);
    std::vector<float> input44(4096 * 2, 0.0f);
    for (int frame = 0; frame < 4096; ++frame) {
        const float t = float(frame) / 44100.0f;
        input44[std::size_t(frame) * 2] = 0.35f * std::sin(Tau * 440.0f * t);
        input44[std::size_t(frame) * 2 + 1] = 0.3f * std::sin(Tau * 660.0f * t + 0.4f);
    }
    std::vector<float> rebound44 = input44;
    renderer.process(rebound44.data(), 4096);
    std::vector<float> expected44 = input44;
    fresh44.process(expected44.data(), 4096);
    ok &= check(max_abs_diff(rebound44, expected44) <= 1e-6f,
                "rebind to 44.1 kHz must match a fresh renderer");

    // 同一采样率 rebind 也要清空状态（与 fresh 结果一致）。
    std::vector<float> dirty = stereo_tone(2048, 300.0f, 500.0f, 0.5f);
    renderer.process(dirty.data(), 2048);
    renderer.rebindSampleRate(44100);
    std::vector<float> after = input44;
    renderer.process(after.data(), 4096);
    ok &= check(max_abs_diff(after, expected44) <= 1e-6f,
                "rebind resets state even when the sample rate is unchanged");
    return ok;
}

bool reset_checks() {
    bool ok = true;
    SpatialRenderer renderer;
    renderer.configure(SR, Profile::Apple);
    std::vector<float> loud(2048 * 2, 0.0f);
    for (int frame = 0; frame < 2048; ++frame) {
        loud[std::size_t(frame) * 2] = 0.8f * std::sin(Tau * 110.0f * float(frame) / float(SR));
        loud[std::size_t(frame) * 2 + 1] = -0.6f;
    }
    renderer.process(loud.data(), 2048);
    renderer.reset();
    std::vector<float> silence(2048 * 2, 0.0f);
    renderer.process(silence.data(), 2048);
    ok &= check(std::all_of(silence.begin(), silence.end(), [](float x) { return x == 0.0f; }),
                "reset must clear all residual state and old tails");
    return ok;
}

bool profile_switch_and_chunk_checks() {
    bool ok = true;
    const auto input = stereo_tone(4096, 440.0f, 660.0f, 0.35f);
    SpatialRenderer renderer;
    renderer.configure(SR, Profile::Apple);
    auto dirty = stereo_tone(2048, 300.0f, 500.0f, 0.5f);
    renderer.process(dirty.data(), 2048);

    renderer.setProfile(Profile::Sony);
    std::vector<float> sony = input;
    renderer.process(sony.data(), 4096);
    ok &= check(max_abs_diff(sony, render(Profile::Sony, input)) <= 1e-6f,
                "setProfile resets state and recomputes for the new profile");

    renderer.setProfile(Profile::Off);
    ok &= check(!renderer.active() && renderer.profile() == Profile::Off,
                "setProfile(Off) deactivates the renderer");
    std::vector<float> passthrough = input;
    renderer.process(passthrough.data(), 4096);
    ok &= check(passthrough == input, "setProfile(Off) passes audio through unchanged");

    renderer.configure(SR, Profile::Apple);
    std::vector<float> whole = input;
    renderer.process(whole.data(), 4096);
    ok &= check(max_abs_diff(whole, render(Profile::Apple, input)) <= 1e-6f,
                "re-enabling after Off starts from clean state");

    for (const auto profile : Profiles) {
        SpatialRenderer chunked;
        chunked.configure(SR, profile);
        std::vector<float> streamed = input;
        int offset = 0;
        const std::array<int, 5> sizes{1, 7, 64, 511, 1024};
        int index = 0;
        while (offset < 4096) {
            const int frames = std::min(sizes[std::size_t(index % sizes.size())], 4096 - offset);
            chunked.process(streamed.data() + std::size_t(offset) * 2, frames);
            offset += frames;
            ++index;
        }
        const auto reference = render(profile, input);
        ok &= check(max_abs_diff(streamed, reference) <= 1e-6f,
                    "chunked streaming must equal one-shot processing (deterministic state)");
    }
    return ok;
}
} // namespace

int main() {
    bool ok = true;
    ok &= mapping_checks();
    ok &= passthrough_checks();
    ok &= silence_checks();
    ok &= hot_signal_checks();
    ok &= distinguishable_checks();
    ok &= channel_symmetry_checks();
    ok &= impulse_itd_checks();
    ok &= width_checks();
    ok &= bass_checks();
    ok &= rebind_checks();
    ok &= reset_checks();
    ok &= profile_switch_and_chunk_checks();
    if (ok) {
        std::printf("SpatialRenderer checks passed\n");
    }
    return ok ? 0 : 1;
}
