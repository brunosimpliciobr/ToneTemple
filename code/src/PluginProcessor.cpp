#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace tt
{
void Chain::build (APVTS& s, int path, const double* bpm)
{
    const auto p = pathPrefix (path);
    fx[kComp] = std::make_unique<Compressor> (s, p);
    fx[kScreamer] = std::make_unique<Screamer> (s, p);
    fx[kRodent] = std::make_unique<Rodent> (s, p);
    fx[kAmp] = std::make_unique<Amp> (s, p);
    auto c = std::make_unique<Cab> (s, p);
    cab = c.get();
    fx[kCab] = std::move (c);
    fx[kEq] = std::make_unique<ParametricEq> (s, p);
    fx[kChorus] = std::make_unique<Chorus> (s, p);
    fx[kDelay] = std::make_unique<DigitalDelay> (s, p, bpm);
    fx[kReverb] = std::make_unique<PlateReverb> (s, p);
    for (int i = 0; i < kNumBlocks; ++i) on[(size_t) i].attach (s, paramId (path, i, "on"));
    Order o;
    for (int i = 0; i < kNumBlocks; ++i) o[(size_t) i] = i;
    setOrder (o);
}

void Chain::setOrder (const Order& o)
{
    juce::uint64 packed = 0;
    for (int i = 0; i < kNumBlocks; ++i) packed |= (juce::uint64) (o[(size_t) i] & 15) << (4 * i);
    order.store (packed);
}

Order Chain::getOrder() const
{
    const auto packed = order.load();
    Order o {};
    for (int i = 0; i < kNumBlocks; ++i) o[(size_t) i] = (int) ((packed >> (4 * i)) & 15);
    return o;
}

void Chain::prepare (double sr)
{
    fadeStep = (float) (1.0 / (0.01 * sr));
    for (int i = 0; i < kNumBlocks; ++i)
    {
        fx[(size_t) i]->prepare (sr);
        for (auto& d : bypassDelay) d[(size_t) i].prepare (fx[(size_t) i]->latency() + 4);
        fade[(size_t) i] = on[(size_t) i].on() ? 1.0f : 0.0f;
    }
}

void Chain::reset()
{
    for (int i = 0; i < kNumBlocks; ++i)
    {
        fx[(size_t) i]->reset();
        for (auto& d : bypassDelay) d[(size_t) i].reset();
    }
}

int Chain::latency() const
{
    int total = 0;
    for (auto& f : fx) total += f->latency();
    return total;
}

void Chain::process (Buffer& b)
{
    const int n = b.getNumSamples();
    for (int id : getOrder())
    {
        const auto u = (size_t) id;
        const bool enabled = on[u].on();
        const bool active = enabled || fade[u] > 0.0f;
        const int lat = fx[u]->latency();

        // sinal seco (com a mesma latência do bloco, para o bypass não mudar o tempo)
        for (int c = 0; c < 2; ++c)
        {
            auto* src = b.getReadPointer (c);
            auto* d = dry.getWritePointer (c);
            auto& line = bypassDelay[c][u];
            for (int k = 0; k < n; ++k)
            {
                if (lat == 0) { d[k] = src[k]; continue; }
                line.push (src[k]);
                d[k] = line.read ((float) lat + 1.0f);
            }
        }
        if (! active)
        {
            for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, dry, c, 0, n);
            continue;
        }
        if (enabled && fade[u] <= 0.0f) fx[u]->reset();
        fx[u]->process (b);

        float f = fade[u];
        for (int k = 0; k < n; ++k)
        {
            f = juce::jlimit (0.0f, 1.0f, f + (enabled ? fadeStep : -fadeStep));
            for (int c = 0; c < 2; ++c)
            {
                auto* w = b.getWritePointer (c);
                const float d = dry.getSample (c, k);
                w[k] = d + f * (w[k] - d);
            }
        }
        fade[u] = f;
    }
}
}

ToneTempleProcessor::ToneTempleProcessor()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ToneTemple", tt::createLayout())
{
    inMode.attach (apvts, "in_mode"); inDb.attach (apvts, "in_gain"); outDb.attach (apvts, "out_gain");
    routing.attach (apvts, "routing"); phaseB.attach (apvts, "b_phase");
    level[0].attach (apvts, "a_level"); level[1].attach (apvts, "b_level");
    pan[0].attach (apvts, "a_pan"); pan[1].attach (apvts, "b_pan");
    for (int i = 0; i < 2; ++i) { chains[i].build (apvts, i, &bpm); work[i].setSize (2, tt::Block::maxChunk); }
}

bool ToneTempleProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet();
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void ToneTempleProcessor::prepareToPlay (double sr, int)
{
    for (auto& c : chains) c.prepare (sr);
    inGain.reset (sr, 0.02); outGain.reset (sr, 0.02);
    for (auto& m : mix) m.reset (sr, 0.02);
    inGain.setCurrentAndTargetValue (tt::db (inDb.get()));
    outGain.setCurrentAndTargetValue (tt::db (outDb.get()));
    wasDual = routing.index() == 1;
    setLatencySamples (chains[0].latency());
}

void ToneTempleProcessor::reset() { for (auto& c : chains) c.reset(); }

void ToneTempleProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;

    const int total = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels();
    if (buffer.getNumChannels() < 2) { buffer.clear(); return; }

    for (int start = 0; start < total; start += tt::Block::maxChunk)
    {
        const int n = juce::jmin (tt::Block::maxChunk, total - start);
        const int mode = inMode.index();
        const bool dual = routing.index() == 1;
        inGain.setTargetValue (tt::db (inDb.get()));
        outGain.setTargetValue (tt::db (outDb.get()));

        const float* srcL = buffer.getReadPointer (0, start);
        const float* srcR = numIn > 1 ? buffer.getReadPointer (1, start) : srcL;
        if (mode == 1) srcR = srcL;
        else if (mode == 2) srcL = srcR;

        for (auto& w : work) w.setSize (2, n, false, false, true);
        for (auto& c : chains) c.dry.setSize (2, n, false, false, true);
        for (int k = 0; k < n; ++k)
        {
            const float g = inGain.getNextValue();
            work[0].setSample (0, k, srcL[k] * g);
            work[0].setSample (1, k, srcR[k] * g);
        }
        if (dual)
        {
            if (! wasDual) chains[1].reset();
            for (int c = 0; c < 2; ++c) work[1].copyFrom (c, 0, work[0], c, 0, n);
        }
        wasDual = dual;

        chains[0].process (work[0]);
        if (dual) chains[1].process (work[1]);

        for (int p = 0; p < 2; ++p)
        {
            const float g = tt::db (level[p].get()) * (p == 1 && phaseB.on() ? -1.0f : 1.0f);
            mix[2 * p].setTargetValue (g * juce::jmin (1.0f, 1.0f - pan[p].get()));
            mix[2 * p + 1].setTargetValue (g * juce::jmin (1.0f, 1.0f + pan[p].get()));
        }
        for (int c = 0; c < 2; ++c)
        {
            auto* out = buffer.getWritePointer (c, start);
            for (int k = 0; k < n; ++k)
            {
                float y = work[0].getSample (c, k) * mix[c].getNextValue();
                const float gb = mix[2 + c].getNextValue();
                if (dual) y += work[1].getSample (c, k) * gb;
                out[k] = y;
            }
        }
        for (int k = 0; k < n; ++k)
        {
            const float g = outGain.getNextValue();
            for (int c = 0; c < 2; ++c)
            {
                auto* out = buffer.getWritePointer (c, start);
                out[k] *= g;
                if (! std::isfinite (out[k])) { out[k] = 0; reset(); }
            }
        }
    }
}

void ToneTempleProcessor::setOrder (int path, const tt::Order& o)
{
    chains[path].setOrder (o);
    juce::StringArray keys;
    for (int id : o) keys.add (tt::blocks()[(size_t) id].key);
    apvts.state.setProperty (tt::pathPrefix (path) + "order", keys.joinIntoString (","), nullptr);
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

bool ToneTempleProcessor::loadIr (int path, const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 8 || reader->lengthInSamples > (juce::int64) (reader->sampleRate * 10))
        return false;
    reader.reset();
    auto* cab = chains[path].cab;
    cab->conv.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::yes,
                                   8192, juce::dsp::Convolution::Normalise::yes);
    cab->irLoaded.store (true);
    apvts.state.setProperty (tt::pathPrefix (path) + "ir", file.getFullPathName(), nullptr);
    return true;
}

juce::String ToneTempleProcessor::irName (int path) const
{
    const auto full = apvts.state.getProperty (tt::pathPrefix (path) + "ir").toString();
    if (full.isEmpty()) return "Nenhum IR carregado";
    const juce::File f (full);
    return f.existsAsFile() ? f.getFileName() : f.getFileName() + " (arquivo ausente)";
}

void ToneTempleProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void ToneTempleProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));

    for (int path = 0; path < 2; ++path)
    {
        const auto keys = juce::StringArray::fromTokens (apvts.state.getProperty (tt::pathPrefix (path) + "order").toString(), ",", "");
        std::vector<int> ids;
        for (const auto& k : keys)
            for (int i = 0; i < tt::kNumBlocks; ++i)
                if (k == tt::blocks()[(size_t) i].key && std::find (ids.begin(), ids.end(), i) == ids.end()) ids.push_back (i);
        for (int i = 0; i < tt::kNumBlocks; ++i)            // blocos ausentes (sessão antiga) vão para o fim
            if (std::find (ids.begin(), ids.end(), i) == ids.end()) ids.push_back (i);
        tt::Order o {};
        std::copy (ids.begin(), ids.end(), o.begin());
        chains[path].setOrder (o);

        const juce::String ir = apvts.state.getProperty (tt::pathPrefix (path) + "ir").toString();
        chains[path].cab->irLoaded.store (false);
        if (juce::File::isAbsolutePath (ir) && juce::File (ir).existsAsFile()) loadIr (path, juce::File (ir));
    }
}

juce::AudioProcessorEditor* ToneTempleProcessor::createEditor() { return new ToneTempleEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ToneTempleProcessor(); }
