#pragma once
#include "Common.h"

namespace tt
{
/** Gabinete: aproximações em filtros de cada combinação de caixa/falante, ou IR do usuário. */
struct Cab : Block
{
    Param model, ampSel, mic, distance, lowcut, highcut, level, useIr;
    juce::dsp::Convolution conv;
    std::atomic<bool> irLoaded { false };

    struct Voice { float hp, hpQ, resHz, resDb, midHz, midDb, p1Hz, p1Db, p2Hz, p2Db, lp; };

    struct Ch { Biquad hp, res, mid, p1, p2, lp1, lp2, mic, prox, lc, hc; Delay room; } ch[2];
    double rate = 48000;

    Cab (APVTS& s, const juce::String& p)
    {
        model.attach (s, p + "cab_model");   ampSel.attach (s, p + "amp_model");
        mic.attach (s, p + "cab_mic");       distance.attach (s, p + "cab_distance");
        lowcut.attach (s, p + "cab_lowcut"); highcut.attach (s, p + "cab_highcut");
        level.attach (s, p + "cab_level");   useIr.attach (s, p + "cab_useir");
    }

    /** Índices 1..9 das opções de gabinete (0 = automático pelo amp). */
    static const Voice& voice (int i)
    {
        static const Voice v[] = {
            //  hp    Q   res  dB    mid  dB    p1  dB    p2  dB    lp
            {   80, 0.9f, 110, 3.0f, 450, -4, 2400, 4, 4200, 3, 5600 }, // 2x12 estilo Jensen C12N
            {   70, 0.8f, 100, 2.0f, 500, -2, 2000, 2, 3400, 3, 5200 }, // 2x12 estilo JBL D120
            {   85, 0.9f, 120, 2.0f, 700, -2, 1800, 2, 3600, 6, 6000 }, // 2x12 estilo Alnico Blue
            {   80, 1.0f, 115, 3.0f, 400, -3, 1500, 3, 2800, 4, 4800 }, // 2x12 estilo Greenback
            {   75, 1.2f, 110, 4.0f, 500, -4, 2100, 4, 3800, 2, 4600 }, // 4x12 estilo G12M
            {   78, 1.2f, 120, 3.5f, 600, -2, 2300, 5, 3200, 3, 5000 }, // 4x12 estilo V30
            {   70, 1.3f, 100, 4.0f, 500, -5, 2000, 1, 4300, 4, 5200 }, // 4x12 estilo G12T-75
            {   75, 0.9f, 105, 2.5f, 400, -3, 2200, 5, 4000, 2, 5400 }, // 4x10 estilo Jensen P10R
            {   38, 1.1f,  70, 4.0f, 350, -4, 1200, 2, 2500, 1, 4000 }, // 1x15 de baixo
        };
        return v[juce::jlimit (1, 9, i) - 1];
    }
    static int autoVoice (int amp) { constexpr int a[] = { 1, 3, 5, 8 }; return a[juce::jlimit (0, 3, amp)]; }

    void prepare (double sr) override
    {
        rate = sr;
        conv.prepare ({ sr, (juce::uint32) maxChunk, 2 });
        for (auto& c : ch) c.room.prepare ((int) (sr * 0.02));
        reset();
    }
    void reset() override
    {
        conv.reset();
        for (auto& c : ch)
        {
            for (auto* f : { &c.hp, &c.res, &c.mid, &c.p1, &c.p2, &c.lp1, &c.lp2, &c.mic, &c.prox, &c.lc, &c.hc }) f->reset();
            c.room.reset();
        }
    }
    void process (Buffer& b) override
    {
        const int n = b.getNumSamples();
        const bool ir = useIr.on() && irLoaded.load();
        const int sel = model.index();
        const auto& v = voice (sel == 0 ? autoVoice (ampSel.index()) : sel);
        const float m = mic.get(), dist = distance.get(), out = db (level.get());

        if (ir)
        {
            juce::dsp::AudioBlock<float> block (b);
            conv.process (juce::dsp::ProcessContextReplacing<float> (block));
        }
        for (int i = 0; i < 2; ++i)
        {
            auto& c = ch[i];
            c.hp.highPass (rate, v.hp, v.hpQ);
            c.res.peak (rate, v.resHz, 1.4, v.resDb);
            c.mid.peak (rate, v.midHz, 0.9, v.midDb);
            c.p1.peak (rate, v.p1Hz, 1.6, v.p1Db);
            c.p2.peak (rate, v.p2Hz, 2.2, v.p2Db);
            c.lp1.lowPass (rate, v.lp, 0.8);
            c.lp2.lowPass (rate, v.lp * 1.15, 0.65);
            c.mic.shelf (rate, 2500, 4.0 - 12.0 * m, true);       // 0 = centro do cone, 1 = borda
            c.prox.shelf (rate, 180, 4.0 - 7.0 * dist, false);   // proximidade
            c.lc.highPass (rate, lowcut.get());
            c.hc.lowPass (rate, highcut.get());

            auto* d = b.getWritePointer (i);
            for (int k = 0; k < n; ++k)
            {
                float x = d[k];
                if (! ir)
                {
                    for (auto* f : { &c.hp, &c.res, &c.mid, &c.p1, &c.p2, &c.lp1, &c.lp2, &c.mic, &c.prox })
                        x = f->process (x);
                    c.room.push (x);
                    x += 0.3f * dist * c.room.read ((float) (rate * (i == 0 ? 0.0043 : 0.0051)));
                }
                d[k] = c.hc.process (c.lc.process (x)) * out;
            }
        }
    }
};
}
