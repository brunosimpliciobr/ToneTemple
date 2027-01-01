#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <vector>

namespace tt
{
using Buffer = juce::AudioBuffer<float>;
using APVTS  = juce::AudioProcessorValueTreeState;
constexpr double pi = juce::MathConstants<double>::pi;

inline float db (float d) { return juce::Decibels::decibelsToGain (d, -100.0f); }

/** Biquad RBJ sem alocação (seguro na thread de áudio). */
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }
    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void set (double nb0, double nb1, double nb2, double a0, double na1, double na2)
    {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0;
    }
    static double clampF (double f, double sr) { return juce::jlimit (10.0, sr * 0.45, f); }

    void lowPass (double sr, double f, double q = 0.707)
    {
        const double w = 2 * pi * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double sr, double f, double q = 0.707)
    {
        const double w = 2 * pi * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double gainDb)
    {
        const double w = 2 * pi * clampF (f, sr) / sr, c = std::cos (w), al = std::sin (w) / (2 * q),
                     A = std::pow (10.0, gainDb / 40.0);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf (double sr, double f, double gainDb, bool high)
    {
        const double w = 2 * pi * clampF (f, sr) / sr, c = std::cos (w), A = std::pow (10.0, gainDb / 40.0),
                     al = std::sin (w) / 2 * std::sqrt (2.0), s = 2 * std::sqrt (A) * al, k = high ? 1.0 : -1.0;
        set (A * ((A + 1) + k * (A - 1) * c + s), -k * 2 * A * ((A - 1) + k * (A + 1) * c), A * ((A + 1) + k * (A - 1) * c - s),
             (A + 1) - k * (A - 1) * c + s, k * 2 * ((A - 1) - k * (A + 1) * c), (A + 1) - k * (A - 1) * c - s);
    }
};

/** Linha de atraso circular com interpolação linear. */
struct Delay
{
    std::vector<float> data;
    int w = 0;
    void prepare (int size) { data.assign ((size_t) juce::jmax (4, size), 0.0f); w = 0; }
    void reset() { std::fill (data.begin(), data.end(), 0.0f); }
    void push (float x) { data[(size_t) w] = x; if (++w >= (int) data.size()) w = 0; }
    /** d = 1 devolve a última amostra escrita. */
    float read (float d) const
    {
        const int n = (int) data.size();
        d = juce::jlimit (1.0f, (float) (n - 2), d);
        float pos = (float) w - d;
        if (pos < 0) pos += (float) n;
        const int i = (int) pos;
        const float f = pos - (float) i;
        return data[(size_t) (i % n)] * (1 - f) + data[(size_t) ((i + 1) % n)] * f;
    }
};

struct Param
{
    std::atomic<float>* v = nullptr;
    void attach (APVTS& s, const juce::String& id) { v = s.getRawParameterValue (id); jassert (v != nullptr); }
    float get() const { return v->load (std::memory_order_relaxed); }
    bool on() const { return get() > 0.5f; }
    int index() const { return juce::roundToInt (get()); }
};

/** Bloco da cadeia: processa estéreo no próprio buffer (no máximo maxChunk amostras). */
struct Block
{
    static constexpr int maxChunk = 64;
    virtual ~Block() = default;
    virtual void prepare (double sr) = 0;
    virtual void reset() = 0;
    virtual void process (Buffer&) = 0;
    virtual int latency() const { return 0; }
};

/** Base dos blocos não lineares: sobreamostragem 4x com latência inteira. */
struct Oversampled : Block
{
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };
    double osr = 192000;

    Oversampled() { os.initProcessing (maxChunk); }
    void prepare (double sr) override { osr = sr * 4; os.reset(); clear(); }
    void reset() override { os.reset(); clear(); }
    int latency() const override { return juce::roundToInt (const_cast<juce::dsp::Oversampling<float>&> (os).getLatencyInSamples()); }

    void process (Buffer& b) override
    {
        juce::dsp::AudioBlock<float> block (b);
        auto up = os.processSamplesUp (block);
        update();
        for (size_t c = 0; c < 2; ++c)
            run ((int) c, up.getChannelPointer (c), (int) up.getNumSamples());
        os.processSamplesDown (block);
    }
    virtual void clear() = 0;
    virtual void update() = 0;
    virtual void run (int channel, float* data, int n) = 0;
};
}
