#pragma once
#include <QAudioBuffer>
#include <memory>

// Uses the public, opaque libswresample/AVOption ABI shipped with Qt. No private
// FFmpeg structures or Qt plugin implementation symbols cross this boundary.
class AudioResampler {
  public:
    AudioResampler();
    ~AudioResampler();
    bool configure(const QAudioFormat &input, const QAudioFormat &output);
    bool convert(const QAudioBuffer &input, QByteArray &output);
    // 处理后的原始 PCM（输入格式的字节序/采样格式与 configure 的 input 相同）直接送进同一条重采样路径。
    bool convertRaw(const char *data, int frames, QByteArray &output);
    bool finish(QByteArray &output);
    bool bypass() const;
    bool dithering() const;
    static bool available();

  private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
