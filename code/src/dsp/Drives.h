#pragma once
#include "Common.h"

namespace tt
{
/** Overdrive no estilo Tube Screamer: sinal limpo somado a um clipping suave com corte de graves. */
struct Screamer : Oversampled
{
    Param drive, tone, level;
    struct Ch { Biquad hp, post, tn; } ch[2];
    float gain = 10, out = 1;

    Screamer (APVTS& s, const juce::String& p) { drive.attach (s, p + "ts_drive"); tone.attach (s, p + "ts_tone"); level.attach (s, p + "ts_level"); }
    void clear() override { for (auto& c : ch) { c.hp.reset(); c.post.reset(); c.tn.reset(); } }
    void update() override
    {
        gain = 11.0f + 107.0f * drive.get() * drive.get();    // 1 + (51k + 500k) / 4k7
        out = db (-18.0f + 30.0f * level.get());
        for (auto& c : ch)
        {
            c.hp.highPass (osr, 720, 0.6);
            c.post.lowPass (osr, 5600, 0.6);
            c.tn.shelf (osr, 1500, -12.0 + 22.0 * tone.get(), true);
        }
    }
    void run (int i, float* d, int n) override
    {
        auto& c = ch[i];
        for (int k = 0; k < n; ++k)
        {
            const float x = d[k];
            const float y = x + 0.55f * std::tanh (c.hp.process (x) * gain / 0.55f);
            d[k] = c.tn.process (c.post.process (y)) * out;
        }
    }
};

/** Distorção no estilo Rat: ganho alto, clipping duro para o terra e filtro passa-baixas. */
struct Rodent : Oversampled
{
    Param dist, filter, volume;
    struct Ch { Biquad hp, emph, bw, flt, dc; } ch[2];
    float gain = 10, out = 1;

    Rodent (APVTS& s, const juce::String& p) { dist.attach (s, p + "rat_dist"); filter.attach (s, p + "rat_filter"); volume.attach (s, p + "rat_volume"); }
    void clear() override { for (auto& c : ch) { c.hp.reset(); c.emph.reset(); c.bw.reset(); c.flt.reset(); c.dc.reset(); } }
    void update() override
    {
        gain = db (6.0f + 56.0f * dist.get());
        out = db (-24.0f + 30.0f * volume.get());
        const double cutoff = 22000.0 * std::pow (475.0 / 22000.0, (double) filter.get());
        for (auto& c : ch)
        {
            c.hp.highPass (osr, 60);
            c.emph.shelf (osr, 1000, 6.0, true);
            c.bw.lowPass (osr, juce::jlimit (1500.0, 20000.0, 4.0e6 / gain)); // largura de banda do op-amp
            c.flt.lowPass (osr, cutoff, 0.6);
            c.dc.highPass (osr, 20);
        }
    }
    void run (int i, float* d, int n) override
    {
        auto& c = ch[i];
        for (int k = 0; k < n; ++k)
        {
            float x = c.bw.process (c.emph.process (c.hp.process (d[k])) * gain) / 0.6f;
            const float x2 = x * x;
            x = 0.6f * x / std::sqrt (std::sqrt (1.0f + x2 * x2));
            d[k] = c.dc.process (c.flt.process (x)) * out;
        }
    }
};
}
