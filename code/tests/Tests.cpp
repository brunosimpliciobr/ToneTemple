#include "../src/PluginEditor.h"
#include <chrono>
#include <cstdio>

using namespace tt;
static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::printf ("FALHOU: %s\n", what.toRawUTF8()); }
}
static void set (ToneTempleProcessor& p, const juce::String& id, float value)
{
    auto* x = p.apvts.getParameter (id);
    check (x != nullptr, "parametro " + id);
    if (x != nullptr) x->setValueNotifyingHost (x->convertTo0to1 (value));
}
struct Stats { float peak = 0, rms = 0; bool finite = true; };

/** Senoide de guitarra (amplitude amp) processada em blocos de tamanho variável. */
static Stats render (ToneTempleProcessor& p, double sr, int maxBlock, float amp, double seconds = 0.5)
{
    p.setRateAndBufferSizeDetails (sr, maxBlock);
    p.prepareToPlay (sr, maxBlock);
    juce::Random rnd (1);
    juce::MidiBuffer midi;
    Stats s;
    double sum = 0; int count = 0, t = 0;
    const int total = (int) (sr * seconds);
    while (t < total)
    {
        const int n = 1 + rnd.nextInt (maxBlock);
        juce::AudioBuffer<float> b (2, n);
        for (int k = 0; k < n; ++k)
        {
            const float x = amp * (float) std::sin (2 * pi * 220.0 * (t + k) / sr);
            b.setSample (0, k, x); b.setSample (1, k, x);
        }
        p.processBlock (b, midi);
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < n; ++k)
            {
                const float y = b.getSample (c, k);
                if (! std::isfinite (y)) s.finite = false;
                s.peak = juce::jmax (s.peak, std::abs (y));
                if (t > total / 2) { sum += (double) y * y; ++count; }
            }
        t += n;
    }
    s.rms = (float) std::sqrt (sum / juce::jmax (1, count));
    return s;
}
static float dbOf (float x) { return juce::Decibels::gainToDecibels (x, -120.0f); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    // 1) cada amp no padrao e no maximo
    for (int m = 0; m < 4; ++m)
        for (float g : { 0.4f, 1.0f })
        {
            ToneTempleProcessor p;
            set (p, "a_amp_model", (float) m); set (p, "a_amp_gain", g);
            if (g > 0.9f) set (p, "a_amp_master", 1.0f);
            const auto s = render (p, 48000, 512, 0.2f);
            std::printf ("amp %d gain %.1f: pico %6.1f dB  rms %6.1f dB\n", m, g, dbOf (s.peak), dbOf (s.rms));
            check (s.finite && s.rms > 0.01f && s.peak < 2.0f, "nivel do amp " + juce::String (m));
        }

    // 2) cada bloco sozinho, em várias taxas
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int b = 0; b < kNumBlocks; ++b)
        {
            ToneTempleProcessor p;
            set (p, "a_amp_on", 0); set (p, "a_cab_on", 0);
            set (p, paramId (0, b, "on"), 1);
            const auto s = render (p, sr, 700, 0.2f);
            if (sr == 48000.0) std::printf ("bloco %-4s: pico %6.1f dB\n", blocks()[(size_t) b].key, dbOf (s.peak));
            check (s.finite && s.rms > 0.005f && s.peak < 3.0f, juce::String ("bloco ") + blocks()[(size_t) b].key);
        }

    // 3) silencio continua silencio com tudo ligado, nas duas cadeias
    {
        ToneTempleProcessor p;
        set (p, "routing", 1);
        for (int path = 0; path < 2; ++path)
            for (int b = 0; b < kNumBlocks; ++b) set (p, paramId (path, b, "on"), 1);
        const auto s = render (p, 48000, 256, 0.0f);
        check (s.finite && s.peak < 1.0e-3f, "silencio (pico " + juce::String (dbOf (s.peak)) + " dB)");

        const auto t0 = std::chrono::steady_clock::now();
        const auto full = render (p, 48000, 128, 0.3f, 4.0);
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("tudo ligado, cadeia dupla: %.1f%% de um nucleo, latencia %d amostras\n", sec / 4.0 * 100, p.getLatencySamples());
        check (full.finite, "tudo ligado");
    }

    // 4) bypass total mantem nivel e latencia
    {
        ToneTempleProcessor p;
        set (p, "a_amp_on", 0); set (p, "a_cab_on", 0);
        const auto s = render (p, 48000, 512, 0.5f);
        check (std::abs (s.peak - 0.5f) < 0.02f, "bypass preserva nivel");
        const int lat = p.getLatencySamples();
        juce::AudioBuffer<float> b (2, 1024); b.clear(); b.setSample (0, 0, 1.0f);
        juce::MidiBuffer midi; p.reset(); p.processBlock (b, midi);
        check (std::abs (b.getSample (0, lat) - 1.0f) < 1.0e-4f, "latencia informada = real no bypass");
    }

    // 5) estado: parametros e ordem voltam
    {
        ToneTempleProcessor a, c;
        set (a, "a_amp_model", 2); set (a, "b_dly_time", 500); set (a, "routing", 1);
        auto o = a.getOrder (0); std::swap (o[0], o[8]); a.setOrder (0, o);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        c.setStateInformation (mb.getData(), (int) mb.getSize());
        check (c.getOrder (0) == o, "ordem da cadeia");
        check (std::abs (c.apvts.getRawParameterValue ("b_dly_time")->load() - 500.0f) < 0.5f, "tempo do delay");
        check ((int) c.apvts.getRawParameterValue ("a_amp_model")->load() == 2, "modelo do amp");
        c.setStateInformation ("lixo", 4);
        check (c.getOrder (0) == o, "estado invalido ignorado");
    }

    // 6) IR do usuario
    {
        ToneTempleProcessor p;
        auto f = juce::File::createTempFile (".wav");
        {
            juce::AudioBuffer<float> ir (1, 512); ir.clear(); ir.setSample (0, 0, 1.0f); ir.setSample (0, 100, 0.3f);
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), 48000, 1, 24, {}, 0));
            w->writeFromAudioSampleBuffer (ir, 0, 512);
        }
        check (p.loadIr (0, f), "carregar IR");
        set (p, "a_cab_useir", 1);
        const auto s = render (p, 48000, 256, 0.2f, 1.0);
        check (s.finite && s.rms > 0.005f, "IR soa");
        check (! p.loadIr (0, juce::File ("/nao/existe.wav")), "IR ausente recusado");
        f.deleteFile();
    }

    // 7) capturas da interface
    if (argc > 1)
    {
        ToneTempleProcessor p;
        set (p, "a_ts_on", 1); set (p, "a_dly_on", 1); set (p, "a_rev_on", 1);
        set (p, "a_amp_model", 2);
        std::unique_ptr<ToneTempleEditor> ed (dynamic_cast<ToneTempleEditor*> (p.createEditor()));
        auto shot = [&] (const char* name)
        {
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File out (juce::String (argv[1]) + "/" + name);
            out.deleteFile();
            juce::FileOutputStream os (out);
            juce::PNGImageFormat().writeImageToStream (img, os);
        };
        shot ("amp.png");
        set (p, "routing", 1);
        ed->select (0, kCab); shot ("cab.png");
        ed->select (1, kEq);  shot ("eq.png");
    }

    std::printf (failures == 0 ? "TODOS OS TESTES PASSARAM\n" : "%d FALHAS\n", failures);
    return failures == 0 ? 0 : 1;
}
