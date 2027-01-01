#pragma once
#include "dsp/Common.h"

namespace tt
{
enum BlockId { kComp, kScreamer, kRodent, kAmp, kCab, kEq, kChorus, kDelay, kReverb, kNumBlocks };

struct Spec
{
    enum Type { Knob, Choice, Toggle };
    Type type; const char* id; const char* name;
    float min, max, def; const char* unit; float skew;   // skew: valor no meio do knob (0 = linear)
    juce::StringArray choices;
};
inline Spec knob (const char* id, const char* n, float def, float mn = 0, float mx = 1, const char* u = "", float mid = 0)
{ return { Spec::Knob, id, n, mn, mx, def, u, mid, {} }; }
inline Spec choice (const char* id, const char* n, juce::StringArray c, int def = 0)
{ return { Spec::Choice, id, n, 0, (float) (c.size() - 1), (float) def, "", 0, c }; }
inline Spec toggle (const char* id, const char* n, bool def)
{ return { Spec::Toggle, id, n, 0, 1, def ? 1.0f : 0.0f, "", 0, {} }; }

inline juce::String u8s (const char* t) { return juce::String::fromUTF8 (t); }

struct BlockInfo { const char* key; const char* title; const char* subtitle; juce::uint32 colour; bool defaultOn; std::vector<Spec> params; };

inline const std::array<BlockInfo, kNumBlocks>& blocks()
{
    static const std::array<BlockInfo, kNumBlocks> b { {
        { "comp", "SQUEEZE", "compressor", 0xffb9bcc2, false, {
            knob ("sens", "Sensitivity", 0.5f), knob ("blend", "Blend", 1.0f), knob ("volume", "Volume", 0.5f),
            choice ("mode", "Hi/Mid/Lo", { "Lo", "Mid", "Hi" }, 1) } },
        { "ts", "SCREAMER 808", "overdrive", 0xff3f8f5b, false, {
            knob ("drive", "Overdrive", 0.35f), knob ("tone", "Tone", 0.5f), knob ("level", "Level", 0.6f) } },
        { "rat", "RODENT", "distortion", 0xff2c2c30, false, {
            knob ("dist", "Distortion", 0.5f), knob ("filter", "Filter", 0.4f), knob ("volume", "Volume", 0.5f) } },
        { "amp", "AMP", "amplificador", 0xffc79a4a, true, {
            choice ("model", "Modelo", { "US Twin", "UK AC Top", "UK 800", "US Bass" }),
            knob ("gain", "Gain", 0.4f), knob ("bass", "Bass", 0.5f), knob ("mid", "Middle", 0.5f),
            knob ("treble", "Treble", 0.55f), knob ("presence", "Presence", 0.4f), knob ("master", "Master", 0.5f),
            knob ("level", "Saída", 0.0f, -18, 18, "dB"), toggle ("bright", "Bright", false),
            knob ("sag", "Sag", 0.3f), knob ("bias", "Bias", 0.5f),
            choice ("ptube", "Válvula de potência", { "Original", "6L6", "EL34", "EL84", "6V6" }),
            choice ("vtube", "Válvula de pré", { "12AX7", "5751", "12AY7", "12AT7", "12AU7" }) } },
        { "cab", "CABINET", "gabinete", 0xff6b4a32, true, {
            choice ("model", "Gabinete", { "Auto (do amp)", "2x12 C12N", "2x12 D120", "2x12 Blue", "2x12 Greenback",
                                           "4x12 G12M", "4x12 V30", "4x12 G12T-75", "4x10 P10R", "1x15 Baixo" }),
            knob ("mic", "Mic centro-borda", 0.35f), knob ("distance", "Distância", 0.2f),
            knob ("lowcut", "Low cut", 40, 20, 500, "Hz", 100), knob ("highcut", "High cut", 12000, 2000, 20000, "Hz", 7000),
            knob ("level", "Level", 0.0f, -18, 18, "dB"), toggle ("useir", "Usar IR", false) } },
        { "eq", "PARAMETRIC EQ", "equalizador", 0xff33465e, false, {
            knob ("lowcut", "Low cut", 20, 20, 500, "Hz", 100),
            knob ("freq1", "Freq 1", 150, 40, 1000, "Hz", 200), knob ("gain1", "Gain 1", 0, -15, 15, "dB"), knob ("q1", "Q 1", 0.9f, 0.3f, 8, "", 1.5f),
            knob ("freq2", "Freq 2", 800, 150, 5000, "Hz", 900), knob ("gain2", "Gain 2", 0, -15, 15, "dB"), knob ("q2", "Q 2", 0.9f, 0.3f, 8, "", 1.5f),
            knob ("freq3", "Freq 3", 3500, 800, 12000, "Hz", 3000), knob ("gain3", "Gain 3", 0, -15, 15, "dB"), knob ("q3", "Q 3", 0.9f, 0.3f, 8, "", 1.5f),
            knob ("highcut", "High cut", 20000, 2000, 20000, "Hz", 7000), knob ("level", "Level", 0, -18, 18, "dB") } },
        { "cho", "CHORUS CE", "modulação", 0xff4f9ec4, false, {
            knob ("rate", "Rate", 0.35f), knob ("depth", "Depth", 0.5f), knob ("width", "Estéreo", 1.0f) } },
        { "dly", "DIGITAL DELAY", "delay", 0xffd9d4c7, false, {
            knob ("time", "Time", 380, 20, 2000, "ms", 400), toggle ("sync", "Sync", false),
            choice ("div", "Divisão", { "1/4", "1/8 pontuada", "1/8", "1/4 tercina", "1/8 tercina", "1/16" }, 1),
            knob ("feedback", "Feedback", 0.35f, 0, 0.95f), knob ("tone", "Tone", 0.7f), knob ("mix", "Mix", 0.3f),
            knob ("width", "Estéreo", 0.6f) } },
        { "rev", "PLATE", "reverb", 0xff8c2f39, false, {
            knob ("decay", "Decay", 0.5f), knob ("predelay", "Pre-delay", 20, 0, 200, "ms"), knob ("damping", "Damping", 0.35f),
            knob ("mix", "Mix", 0.25f) } },
    } };
    return b;
}

inline juce::String pathPrefix (int path) { return path == 0 ? "a_" : "b_"; }
inline juce::String paramId (int path, int block, const char* id) { return pathPrefix (path) + blocks()[(size_t) block].key + "_" + id; }

inline const std::vector<Spec>& globalSpecs()
{
    static const std::vector<Spec> g {
        choice ("in_mode", "Entrada", { juce::String::fromUTF8 ("Estéreo"), "Mono (esquerda)", "Mono (direita)" }, 1),
        knob ("in_gain", "Input", 0, -24, 24, "dB"), knob ("out_gain", "Output", 0, -24, 24, "dB"),
        choice ("routing", "Cadeia", { "Simples (A)", "Dupla (A + B)" }),
        knob ("a_level", "Level A", 0, -24, 12, "dB"), knob ("a_pan", "Pan A", 0, -1, 1),
        knob ("b_level", "Level B", 0, -24, 12, "dB"), knob ("b_pan", "Pan B", 0, -1, 1),
        toggle ("b_phase", "Inverter fase B", false) };
    return g;
}

inline std::unique_ptr<juce::RangedAudioParameter> makeParam (const Spec& s, const juce::String& id, const juce::String& name, int choiceDefault)
{
    const juce::ParameterID pid { id, 1 };
    if (s.type == Spec::Choice) return std::make_unique<juce::AudioParameterChoice> (pid, name, s.choices, choiceDefault);
    if (s.type == Spec::Toggle) return std::make_unique<juce::AudioParameterBool> (pid, name, s.def > 0.5f);
    juce::NormalisableRange<float> r (s.min, s.max);
    if (s.skew > 0) r.setSkewForCentre (s.skew);
    const juce::String unit (s.unit);
    const bool plain = unit.isEmpty() && juce::exactlyEqual (s.min, 0.0f) && s.max <= 1.0f;
    auto attrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([unit, plain] (float v, int)
        {
            if (plain) return juce::String (v * 10.0f, 1);                 // escala 0-10 como num amp
            if (unit == "Hz" || unit == "ms") return juce::String (juce::roundToInt (v)) + " " + unit;
            return juce::String (v, 1) + (unit.isEmpty() ? "" : " " + unit);
        })
        .withValueFromStringFunction ([plain] (const juce::String& t) { return t.getFloatValue() * (plain ? 0.1f : 1.0f); });
    return std::make_unique<juce::AudioParameterFloat> (pid, name, r, s.def, attrs);
}

inline APVTS::ParameterLayout createLayout()
{
    APVTS::ParameterLayout layout;
    for (const auto& s : globalSpecs())
        layout.add (makeParam (s, s.id, s.name, (int) s.def));
    for (int path = 0; path < 2; ++path)
    {
        const juce::String tag = path == 0 ? "A " : "B ";
        for (int b = 0; b < kNumBlocks; ++b)
        {
            const auto& info = blocks()[(size_t) b];
            const juce::String group = tag + info.title + " ";
            layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { paramId (path, b, "on"), 1 }, group + "On", info.defaultOn));
            for (const auto& s : info.params)
            {
                int def = (int) s.def;
                if (path == 1 && b == kAmp && juce::String (s.id) == "model") def = 1; // cadeia B começa no AC
                layout.add (makeParam (s, paramId (path, b, s.id), group + u8s (s.name), def));
            }
        }
    }
    return layout;
}
}
