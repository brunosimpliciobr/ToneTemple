#pragma once
#include "Common.h"

namespace tt
{
/** Tone stack passivo de 3 bandas (análise de Yeh & Smith, DAFx-2006), transformada bilinear. */
struct ToneStack
{
    double B[4] {}, A[4] { 1, 0, 0, 0 }, z[3] {};
    void reset() { z[0] = z[1] = z[2] = 0; }

    struct Parts { double R1, R2, R3, R4, C1, C2, C3; };

    void set (const Parts& p, double sr, double t, double m, double l)
    {
        const double R1 = p.R1, R2 = p.R2, R3 = p.R3, R4 = p.R4, C1 = p.C1, C2 = p.C2, C3 = p.C3, C123 = C1 * C2 * C3;
        const double b1 = t*C1*R1 + m*C3*R3 + l*(C1*R2 + C2*R2) + (C1*R3 + C2*R3);
        const double b2 = t*(C1*C2*R1*R4 + C1*C3*R1*R4) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
                        + m*(C1*C3*R1*R3 + C1*C3*R3*R3 + C2*C3*R3*R3)
                        + l*(C1*C2*R1*R2 + C1*C2*R2*R4 + C1*C3*R2*R4)
                        + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3)
                        + (C1*C2*R1*R3 + C1*C2*R3*R4 + C1*C3*R3*R4);
        const double b3 = l*m*C123*(R1*R2*R3 + R2*R3*R4) - m*m*C123*(R1*R3*R3 + R3*R3*R4)
                        + m*C123*(R1*R3*R3 + R3*R3*R4) + t*C123*R1*R3*R4 - t*m*C123*R1*R3*R4 + t*l*C123*R1*R2*R4;
        const double a1 = (C1*R1 + C1*R3 + C2*R3 + C2*R4 + C3*R4) + m*C3*R3 + l*(C1*R2 + C2*R2);
        const double a2 = m*(C1*C3*R1*R3 - C2*C3*R3*R4 + C1*C3*R3*R3 + C2*C3*R3*R3)
                        + l*m*(C1*C3*R2*R3 + C2*C3*R2*R3) - m*m*(C1*C3*R3*R3 + C2*C3*R3*R3)
                        + l*(C1*C2*R2*R4 + C1*C2*R1*R2 + C1*C3*R2*R4 + C2*C3*R2*R4)
                        + (C1*C2*R1*R4 + C1*C3*R1*R4 + C1*C2*R3*R4 + C1*C2*R1*R3 + C1*C3*R3*R4 + C2*C3*R3*R4);
        const double a3 = l*m*C123*(R1*R2*R3 + R2*R3*R4) - m*m*C123*(R1*R3*R3 + R3*R3*R4)
                        + m*C123*(R3*R3*R4 + R1*R3*R3 - R1*R3*R4) + l*C123*R1*R2*R4 + C123*R1*R3*R4;
        const double c = 2 * sr, c2 = c * c, c3 = c2 * c;
        const double n0 = -b1*c - b2*c2 - b3*c3,   n1 = -b1*c + b2*c2 + 3*b3*c3,
                     n2 =  b1*c + b2*c2 - 3*b3*c3, n3 =  b1*c - b2*c2 + b3*c3;
        const double d0 = -1 - a1*c - a2*c2 - a3*c3,   d1 = -3 - a1*c + a2*c2 + 3*a3*c3,
                     d2 = -3 + a1*c + a2*c2 - 3*a3*c3, d3 = -1 + a1*c - a2*c2 + a3*c3;
        B[0] = n0/d0; B[1] = n1/d0; B[2] = n2/d0; B[3] = n3/d0;
        A[1] = d1/d0; A[2] = d2/d0; A[3] = d3/d0;
    }
    float process (float x)
    {
        const double y = B[0] * x + z[0];
        z[0] = B[1] * x - A[1] * y + z[1];
        z[1] = B[2] * x - A[2] * y + z[2];
        z[2] = B[3] * x - A[3] * y;
        return (float) y;
    }
};

struct AmpModel
{
    ToneStack::Parts stack;
    float preMinDb, preMaxDb;  // faixa do Gain
    float inputHp, brightHz, brightDb;
    bool twoStages;
    int powerTube;             // 1 = 6L6, 2 = EL34, 3 = EL84, 4 = 6V6
    float feedback;            // realimentação negativa: 0 no AC30
    float trimDb;              // nivelamento de volume entre modelos
};

inline const AmpModel& ampModel (int i)
{
    static const AmpModel m[] = {
        // US Twin
        { { 250e3, 250e3, 10e3, 100e3, 250e-12, 100e-9, 47e-9 }, -8, 26,  60, 2200, 6, false, 1, 1.0f, -7.0f },
        // UK AC Top (top boost, aproximado)
        { { 1e6,   1e6,   10e3, 100e3,  50e-12,  22e-9, 22e-9 }, -4, 36,  90, 2800, 5, false, 3, 0.0f, -12.0f },
        // UK 800
        { { 220e3, 1e6,   22e3, 33e3,  470e-12,  22e-9, 22e-9 },  4, 34, 140, 1600, 7, true,  2, 0.7f, -14.5f },
        // US Bass
        { { 250e3, 1e6,   25e3, 56e3,  250e-12,  20e-9, 20e-9 }, -6, 32,  35, 2000, 5, false, 1, 0.6f, -14.5f },
    };
    return m[juce::jlimit (0, 3, i)];
}

struct PowerTube { float headroom, asym, midHz, midDb, topHz; };

inline const PowerTube& powerTube (int i) // 1..4
{
    static const PowerTube t[] = {
        { 1.20f, 0.05f,  450, -1.0f, 12000 },  // 6L6
        { 1.00f, 0.12f,  800,  2.5f, 10500 },  // EL34
        { 0.75f, 0.18f, 2200,  2.0f, 11500 },  // EL84
        { 0.70f, 0.10f,  600,  2.0f,  8500 },  // 6V6
    };
    return t[juce::jlimit (1, 4, i) - 1];
}

struct Amp : Oversampled
{
    Param model, gain, bass, mid, treble, presence, master, level, bright, sag, bias, ptube, vtube;

    struct Ch
    {
        Biquad hp, bright, inter, miller, dc, pmid, pres, otHp, otLp;
        ToneStack stack;
        float env = 0;
    } ch[2];

    struct State { float g1, g2, pg, out, headroom, asym, sag, cold, hot, atk, rel; bool two, ac; } s {};
    int lastModel = -1;

    Amp (APVTS& v, const juce::String& p)
    {
        Param* all[] = { &model, &gain, &bass, &mid, &treble, &presence, &master, &level, &bright, &sag, &bias, &ptube, &vtube };
        const char* ids[] = { "model", "gain", "bass", "mid", "treble", "presence", "master", "level", "bright", "sag", "bias", "ptube", "vtube" };
        for (int i = 0; i < 13; ++i) all[i]->attach (v, p + "amp_" + ids[i]);
    }

    void clear() override
    {
        for (auto& c : ch)
        {
            for (auto* f : { &c.hp, &c.bright, &c.inter, &c.miller, &c.dc, &c.pmid, &c.pres, &c.otHp, &c.otLp }) f->reset();
            c.stack.reset();
            c.env = 0;
        }
    }

    void update() override
    {
        const int mi = model.index();
        if (mi != lastModel) { clear(); lastModel = mi; }
        const auto& m = ampModel (mi);
        const int tube = ptube.index() == 0 ? m.powerTube : ptube.index();
        const auto& pt = powerTube (tube);

        // 12AX7, 5751, 12AY7, 12AT7, 12AU7: ganho relativo aproximado
        static const float mu[] = { 1.0f, 0.70f, 0.44f, 0.60f, 0.20f };
        const float tubeGain = mu[juce::jlimit (0, 4, vtube.index())];
        const float g = gain.get();
        const float preDb = m.preMinDb + (m.preMaxDb - m.preMinDb) * g;
        s.two = m.twoStages;
        s.ac = mi == 1;
        s.g1 = db (preDb * (s.two ? 0.55f : 1.0f)) * tubeGain;
        s.g2 = db (preDb * 0.45f + 6.0f) * tubeGain;
        s.pg = db (-10.0f + 34.0f * master.get());
        s.headroom = pt.headroom;
        s.asym = pt.asym;
        s.sag = sag.get();
        const float b = bias.get();
        s.cold = juce::jmax (0.0f, 0.5f - b) * 0.16f;
        s.hot = juce::jmax (0.0f, b - 0.5f) * 0.5f;
        s.atk = 1.0f - std::exp (-1.0f / (float) (0.006 * osr));
        s.rel = 1.0f - std::exp (-1.0f / (float) (0.12 * osr));
        // volume de saída: master controla o nível além de empurrar o power amp
        s.out = db (-18.0f + 12.0f * master.get() + level.get() + m.trimDb) * (master.get() < 0.1f ? master.get() * 10.0f : 1.0f);

        auto taper = [] (float x) { return (double) x * x; };
        for (auto& c : ch)
        {
            c.hp.highPass (osr, m.inputHp, 0.6);
            c.bright.shelf (osr, m.brightHz, bright.on() ? m.brightDb : 0.0, true);
            c.inter.highPass (osr, s.two ? 180 : 40, 0.6);
            c.miller.lowPass (osr, s.two ? 9000 : 13000, 0.6);
            c.dc.highPass (osr, 20);
            c.stack.set (m.stack, osr, juce::jlimit (0.001f, 0.999f, treble.get()),
                         s.ac ? 0.5 : juce::jlimit (0.001f, 0.999f, mid.get()),
                         juce::jlimit (0.001, 0.999, taper (bass.get())));
            c.pmid.peak (osr, pt.midHz, 0.8, pt.midDb);
            if (s.ac)   // "Cut": quanto maior, mais escuro
                c.pres.lowPass (osr, 14000.0 * std::pow (0.18, (double) presence.get()), 0.6);
            else
                c.pres.shelf (osr, 2500, -3.0 + 12.0 * presence.get() * m.feedback, true);
            c.otHp.highPass (osr, m.inputHp < 50 ? 30 : 65);
            c.otLp.lowPass (osr, pt.topHz);
        }
    }

    static float triode (float x, float bias) { return std::tanh (x + bias) - std::tanh (bias); }

    void run (int i, float* d, int n) override
    {
        auto& c = ch[i];
        for (int k = 0; k < n; ++k)
        {
            float x = c.bright.process (c.hp.process (d[k])) * 2.0f;
            x = c.miller.process (triode (x * s.g1, 0.25f));
            x = c.inter.process (x);
            if (s.two)
                x = c.dc.process (triode (x * s.g2, -0.45f));
            x = c.stack.process (x) * 3.0f;                  // compensa a perda do tone stack

            // power amp com sag (a fonte "afunda" com o sinal) e bias
            const float supply = 1.0f - 0.55f * s.sag * juce::jmin (1.0f, c.env);
            const float h = s.headroom * supply;
            float p = c.pmid.process (x) * s.pg;
            if (s.cold > 0) p -= s.cold * std::tanh (p / s.cold);      // crossover (bias frio)
            float y = h * triode (p / h, s.asym + s.hot);
            const float mag = std::abs (y);
            c.env += (mag - c.env) * (mag > c.env ? s.atk : s.rel);

            d[k] = c.otLp.process (c.otHp.process (c.pres.process (y))) * s.out * 3.0f;
        }
    }
};
}
