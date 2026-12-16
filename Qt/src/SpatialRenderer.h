#pragma once
#include <QString>
#include <memory>

// 风格化双耳空间渲染器（Apple / Sony 风格 / Studio 中性）。
//
// 三种 profile 都是参数化的算法风格化模拟：ITD（Woodworth 球头模型）、
// 随虚拟声源角度变化的头影低通/对侧增益，耳廓/耳道高频染色、早期反射和
// 低频管理均为手工调校的标量参数与 RBJ biquad，不使用任何厂商闭源算法、
// 商标数据、HRTF/IR 采样或外部依赖。处理仅支持交错双声道 f32。
//
// 实时约束：configure()/rebindSampleRate() 时分配延迟线与中间缓冲；process()
// 不分配堆内存、不加锁、不依赖全局状态。状态可 reset()。Off 为严格直通。
class SpatialRenderer {
  public:
    // 数值与 Flutter 侧 audio_set_crossfeed 的级别保持同一语义：0=Off，4/5/6 为三种空间风格。
    enum class Profile { Off = 0, Apple = 4, Sony = 5, Studio = 6 };

    SpatialRenderer();
    ~SpatialRenderer();
    SpatialRenderer(SpatialRenderer &&) noexcept;
    SpatialRenderer &operator=(SpatialRenderer &&) noexcept;
    SpatialRenderer(const SpatialRenderer &) = delete;
    SpatialRenderer &operator=(const SpatialRenderer &) = delete;

    // 完整的 (重新)绑定：按采样率重算 ITD、系数与延迟线容量，并清空全部状态。
    // Off 时不分配延迟线。应在输出格式改变 / open 时调用。
    void configure(int sampleRate, Profile profile);
    // 只切换 profile 并重置状态（同一采样率）；不改变延迟线容量。
    void setProfile(Profile profile);
    // 采样率变化时重算延迟/系数并按需重分配，随后重置状态。
    void rebindSampleRate(int sampleRate);
    // 停用并清空状态，process() 退化为直通。延迟线缓冲保留到下次 configure 复用。
    void deactivate();
    // 清空延迟线、滤波器/积分器/写入位置等全部状态。
    void reset();
    // 原地处理 frames 个交错 stereo 帧：stereo[2*i] 为左，stereo[2*i+1] 为右。
    // 非 active 时严格不动缓冲。
    void process(float *interleavedStereo, int frames);

    Profile profile() const;
    bool active() const;
    int sampleRate() const;
    // 当前采样率下的 ITD 样本数（分数延迟，诊断/测试用）。
    float itdSamples() const;

    // 设置值键：off / apple / sony / studio。未知值归为 Off（不抛异常）。
    static Profile profileFromKey(const QString &key);
    static QString keyForProfile(Profile profile);

  private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
