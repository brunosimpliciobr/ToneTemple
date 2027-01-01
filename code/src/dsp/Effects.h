#pragma once
#include "Common.h"

namespace tt
{
/** Compressor no estilo SP: sensibilidade, mistura paralela, volume e chave Hi/Mid/Lo. */
struct Compressor : Block
{
    Param sens, blend, volume, mode;
    float env = 0;
    double rate = 48000;

    Compressor (APVTS& s, const juce::String& p)
    { sens.attach (s, p + "comp_sens"); blend.attach (s, p + "comp_blend"); volume.attach (s, p + "comp_volume"); mode.attach (s, p + "comp_mode"); }
    void prepare (double sr) override { rate = sr; reset(); }
    void reset() override { env = 0; }
    void process (Buffer& b) override
    {
        const int md = mode.index(); // 0 Lo, 1 Mid, 2 Hi
        const float ratio = md == 0 ? 3.0f : md == 1 ? 6.0f : 12.0f;
        const float thr = -8.0f - 36.0f * sens.get();
        const float slope = 1.0f - 1.0f / ratio;
        const float makeup = db (-thr * slope * 0.5f), vol = db (-12.0f + 24.0f * volume.get()), mix = blend.get();
        const float atk = 1.0f - std::exp (-1.0f / (float) (0.004 * rate));
        const float rel = 1.0f - std::exp (-1.0f / (float) (0.15 * rate));
        auto* l = b.getWritePointer (0);
        auto* r = b.getWritePointer (1);
        for (int k = 0; k < b.getNumSamples(); ++k)
        {
            const float mag = juce::jmax (std::abs (l[k]), std::abs (r[k]));
            env += (mag - env) * (mag > env ? atk : rel);
            const float over = juce::jmax (0.0f, juce::Decibels::gainToDecibels (env, -100.0f) - thr);
            const float g = (1.0f - mix + mix * db (-over * slope) * makeup) * vol;
            l[k] *= g; r[k] *= g;
        }
    }
};

struct ParametricEq : Block
{
    Param lowcut, f[3], g[3], q[3], highcut, level;
    Biquad bq[2][5];
    double rate = 48000;

    ParametricEq (APVTS& s, const juce::String& p)
    {
        lowcut.attach (s, p + "eq_lowcut"); highcut.attach (s, p + "eq_highcut"); level.attach (s, p + "eq_level");
        for (int i = 0; i < 3; ++i)
        {
            const auto n = juce::String (i + 1);
            f[i].attach (s, p + "eq_freq" + n); g[i].attach (s, p + "eq_gain" + n); q[i].attach (s, p + "eq_q" + n);
        }
    }
    void prepare (double sr) override { rate = sr; reset(); }
    void reset() override { for (auto& c : bq) for (auto& x : c) x.reset(); }
    void process (Buffer& b) override
    {
        const float out = db (level.get());
        for (int c = 0; c < 2; ++c)
        {
            bq[c][0].highPass (rate, lowcut.get());
            for (int i = 0; i < 3; ++i) bq[c][i + 1].peak (rate, f[i].get(), q[i].get(), g[i].get());
            bq[c][4].lowPass (rate, highcut.get());
            auto* d = b.getWritePointer (c);
            for (int k = 0; k < b.getNumSamples(); ++k)
            {
                float x = d[k];
                for (auto& s : bq[c]) x = s.process (x);
                d[k] = x * out;
            }
        }
    }
};

/** Chorus no estilo CE-2; em estéreo os LFOs de cada lado são defasados. */
struct Chorus : Block
{
    Param rate_, depth, width;
    Delay line[2];
    Biquad lp[2];
    double rate = 48000, phase = 0;

    Chorus (APVTS& s, const juce::String& p) { rate_.attach (s, p + "cho_rate"); depth.attach (s, p + "cho_depth"); width.attach (s, p + "cho_width"); }
    void prepare (double sr) override { rate = sr; for (auto& l : line) l.prepare ((int) (sr * 0.03)); reset(); }
    void reset() override { for (auto& l : line) l.reset(); for (auto& f : lp) f.reset(); phase = 0; }
    void process (Buffer& b) override
    {
        const double inc = (0.1 + 4.9 * rate_.get() * rate_.get()) / rate;
        const float dep = (float) (0.0028 * rate) * depth.get(), base = (float) (0.0065 * rate);
        for (auto& f : lp) f.lowPass (rate, 7500);
        for (int k = 0; k < b.getNumSamples(); ++k)
        {
            for (int c = 0; c < 2; ++c)
            {
                const double ph = phase + (c == 1 ? 0.5 * width.get() : 0.0);
                const float lfo = (float) std::sin (2 * pi * ph);
                auto* d = b.getWritePointer (c);
                line[c].push (lp[c].process (d[k]));
                d[k] = 0.7f * (d[k] + line[c].read (base + dep * lfo));
            }
            phase += inc;
            if (phase >= 1) phase -= 1;
        }
    }
};

/** Delay digital estéreo com sincronismo ao andamento do host. */
struct DigitalDelay : Block
{
    static constexpr float maxSeconds = 2.0f;
    Param time, sync, division, feedback, tone, mix, width;
    const double* bpm;
    Delay line[2];
    Biquad lp[2], hp[2];
    double rate = 48000;
    float current = -1;

    DigitalDelay (APVTS& s, const juce::String& p, const double* hostBpm) : bpm (hostBpm)
    {
        time.attach (s, p + "dly_time"); sync.attach (s, p + "dly_sync"); division.attach (s, p + "dly_div");
        feedback.attach (s, p + "dly_feedback"); tone.attach (s, p + "dly_tone"); mix.attach (s, p + "dly_mix"); width.attach (s, p + "dly_width");
    }
    void prepare (double sr) override { rate = sr; for (auto& l : line) l.prepare ((int) (sr * (maxSeconds + 0.05f))); reset(); }
    void reset() override { for (auto& l : line) l.reset(); for (auto& f : lp) f.reset(); for (auto& f : hp) f.reset(); current = -1; }
    float targetSeconds() const
    {
        if (! sync.on()) return time.get() * 0.001f;
        static const float beats[] = { 1.0f, 0.75f, 0.5f, 2.0f / 3.0f, 1.0f / 3.0f, 0.25f }; // 1/4, 1/8 pont., 1/8, 1/4 tri, 1/8 tri, 1/16
        return juce::jmin (maxSeconds, (float) (60.0 / juce::jlimit (30.0, 300.0, *bpm)) * beats[juce::jlimit (0, 5, division.index())]);
    }
    void process (Buffer& b) override
    {
        const float target = (float) (targetSeconds() * rate);
        if (current < 0) current = target;
        const float glide = 1.0f - std::exp (-1.0f / (float) (0.08 * rate));
        const float fb = feedback.get(), wet = mix.get(), spread = (float) (0.015 * rate) * width.get();
        for (int c = 0; c < 2; ++c)
        {
            lp[c].lowPass (rate, 1200.0 * std::pow (16.0, (double) tone.get()));
            hp[c].highPass (rate, 60);
        }
        for (int k = 0; k < b.getNumSamples(); ++k)
        {
            current += (target - current) * glide;
            for (int c = 0; c < 2; ++c)
            {
                auto* d = b.getWritePointer (c);
                const float echo = line[c].read (current);
                const float wetOut = c == 0 || spread <= 0 ? echo : line[c].read (current + spread);
                line[c].push (d[k] + fb * hp[c].process (lp[c].process (echo)));
                d[k] += wet * wetOut;
            }
        }
    }
};

/** Reverb plate (topologia de Jon Dattorro, 1997). */
struct PlateReverb : Block
{
    Param decay, predelay, damping, mix;
    double rate = 48000;

    Delay pre, in[4], ap1[2], d1[2], ap2[2], d2[2];
    float len1[2] {}, len2[2] {}, lenA[2] {}, lenB[2] {}, inLen[4] {}, damp[2] {}, bw = 0;

    PlateReverb (APVTS& s, const juce::String& p)
    { decay.attach (s, p + "rev_decay"); predelay.attach (s, p + "rev_predelay"); damping.attach (s, p + "rev_damping"); mix.attach (s, p + "rev_mix"); }

    float scale (int samples) const { return (float) (samples * rate / 29761.0); }
    static void make (Delay& d, float len) { d.prepare ((int) len + 64); }

    void prepare (double sr) override
    {
        rate = sr;
        pre.prepare ((int) (sr * 0.21));
        const int il[] = { 142, 107, 379, 277 }, a[] = { 672, 908 }, b[] = { 4453, 4217 }, c[] = { 1800, 2656 }, d[] = { 3720, 3163 };
        for (int i = 0; i < 4; ++i) { inLen[i] = scale (il[i]); make (in[i], inLen[i]); }
        for (int i = 0; i < 2; ++i)
        {
            lenA[i] = scale (a[i]); make (ap1[i], lenA[i]);
            len1[i] = scale (b[i]); make (d1[i], len1[i]);
            lenB[i] = scale (c[i]); make (ap2[i], lenB[i]);
            len2[i] = scale (d[i]); make (d2[i], len2[i]);
        }
        reset();
    }
    void reset() override
    {
        pre.reset();
        for (auto& d : in) d.reset();
        for (auto* set : { ap1, d1, ap2, d2 }) { set[0].reset(); set[1].reset(); }
        damp[0] = damp[1] = bw = 0;
    }
    static float allpass (Delay& d, float len, float g, float x)
    {
        const float z = d.read (len), v = x - g * z;
        d.push (v);
        return z + g * v;
    }
    void process (Buffer& buf) override
    {
        const float dec = 0.2f + 0.75f * decay.get(), dm = 0.05f + 0.7f * damping.get(), wet = mix.get();
        const float pd = juce::jmax (1.0f, (float) (predelay.get() * 0.001 * rate));
        auto* l = buf.getWritePointer (0);
        auto* r = buf.getWritePointer (1);
        for (int k = 0; k < buf.getNumSamples(); ++k)
        {
            pre.push (0.5f * (l[k] + r[k]));
            bw += 0.9995f * (pre.read (pd) - bw);
            float x = bw;
            x = allpass (in[0], inLen[0], 0.75f, x);  x = allpass (in[1], inLen[1], 0.75f, x);
            x = allpass (in[2], inLen[2], 0.625f, x); x = allpass (in[3], inLen[3], 0.625f, x);

            const float tail[2] = { d2[1].read (len2[1]), d2[0].read (len2[0]) };
            for (int i = 0; i < 2; ++i)
            {
                float y = allpass (ap1[i], lenA[i], -0.7f, x + dec * tail[i]);
                const float z = d1[i].read (len1[i]);
                d1[i].push (y);
                damp[i] += (1.0f - dm) * (z - damp[i]);
                y = allpass (ap2[i], lenB[i], 0.5f, damp[i] * dec);
                d2[i].push (y);
            }
            auto t = [this] (Delay& d, int s) { return d.read (scale (s)); };
            const float wl = 0.6f * (t (d1[1], 266) + t (d1[1], 2974) - t (ap2[1], 1913) + t (d2[1], 1996)
                                   - t (d1[0], 1990) - t (ap2[0], 187) - t (d2[0], 1066));
            const float wr = 0.6f * (t (d1[0], 353) + t (d1[0], 3627) - t (ap2[0], 1228) + t (d2[0], 2673)
                                   - t (d1[1], 2111) - t (ap2[1], 335) - t (d2[1], 121));
            l[k] = l[k] * (1.0f - 0.5f * wet) + wl * wet;
            r[k] = r[k] * (1.0f - 0.5f * wet) + wr * wet;
        }
    }
};
}
