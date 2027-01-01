#include "PluginEditor.h"

using namespace tt;
namespace
{
constexpr int W = 1100, H = 720;
const juce::Colour cream (0xffefe6d2), ink (0xff1a1512), brass (0xffc9a45c);

juce::Font font (float h, bool bold = false) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

void screw (juce::Graphics& g, float x, float y)
{
    g.setGradientFill ({ juce::Colour (0xffe8e8e8), x - 4, y - 4, juce::Colour (0xff55555a), x + 5, y + 5, false });
    g.fillEllipse (x - 6, y - 6, 12, 12);
    g.setColour (ink.withAlpha (0.7f));
    g.drawLine (x - 3.5f, y - 2.5f, x + 3.5f, y + 2.5f, 1.6f);
}

/** Textura determinística (tolex, escovado, madeira). */
void grain (juce::Graphics& g, juce::Rectangle<int> r, int count, float alpha, float length)
{
    juce::Random rnd (7);
    for (int i = 0; i < count; ++i)
    {
        g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (alpha * rnd.nextFloat()));
        g.fillRect ((float) r.getX() + rnd.nextFloat() * ((float) r.getWidth() - length),
                    (float) r.getY() + rnd.nextFloat() * (float) (r.getHeight() - 2), length, 1.4f);
    }
}

struct Face { juce::uint32 plate, tolex, text; const char* name; };
const Face& ampFace (int m)
{
    static const Face f[] = {
        { 0xffc8ccd0, 0xff17181b, 0xff17181b, "US Twin" },
        { 0xff7a2f2a, 0xff24150f, 0xfff3e2b8, "UK AC Top" },
        { 0xffc9a45c, 0xff121212, 0xff1a1512, "UK 800" },
        { 0xffd8c39a, 0xff8a6a3c, 0xff2a1c10, "US Bass" },
    };
    return f[juce::jlimit (0, 3, m)];
}

/** Um controle com rótulo, ligado a um parâmetro. */
struct Control : juce::Component
{
    Control (APVTS& s, const juce::String& id, const juce::String& text, Spec::Type type)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (font (13.0f, true));
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);
        setComponentID (id);
        if (type == Spec::Knob)
        {
            slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 17);
            slider.setTitle (text);
            addAndMakeVisible (slider);
            sa = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
            auto* p = s.getParameter (id);
            slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        }
        else if (type == Spec::Choice)
        {
            box.addItemList (s.getParameter (id)->getAllValueStrings(), 1);
            box.setTitle (text);
            addAndMakeVisible (box);
            ca = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
        }
        else
        {
            button.setTitle (text);
            addAndMakeVisible (button);
            ba = std::make_unique<APVTS::ButtonAttachment> (s, id, button);
        }
    }
    void setText (const juce::String& t) { label.setText (t, juce::dontSendNotification); }
    void setColour (juce::Colour c)
    {
        label.setColour (juce::Label::textColourId, c);
        slider.setColour (juce::Slider::textBoxTextColourId, c);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (18));
        slider.setBounds (r);
        box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 28));
        button.setBounds (r.withSizeKeepingCentre (48, 40));
    }
    juce::Label label;
    juce::Slider slider;
    juce::ComboBox box;
    juce::ToggleButton button;
    std::unique_ptr<APVTS::SliderAttachment> sa;
    std::unique_ptr<APVTS::ComboBoxAttachment> ca;
    std::unique_ptr<APVTS::ButtonAttachment> ba;
};
}

TempleLook::TempleLook()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff211b17));
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::ComboBox::outlineColourId, brass.withAlpha (0.7f));
    setColour (juce::ComboBox::arrowColourId, brass);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff211b17));
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, brass);
    setColour (juce::PopupMenu::highlightedTextColourId, ink);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a302a));
    setColour (juce::TextButton::textColourOffId, cream);
}

void TempleLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 6.0f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);

    for (int i = 0; i <= 10; ++i)     // escala 0-10 gravada na chapa
    {
        const float t = a0 + (a1 - a0) * (float) i / 10.0f;
        g.setColour (s.findColour (juce::Slider::textBoxTextColourId).withAlpha (0.55f));
        g.drawLine ({ c.getPointOnCircumference (r + 2, t), c.getPointOnCircumference (r + 5, t) }, 1.2f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - r + 2, c.y - r + 5, 2 * r, 2 * r);
    g.setGradientFill ({ juce::Colour (0xff4a4a4e), c.x - r, c.y - r, juce::Colour (0xff0c0c0e), c.x + r, c.y + r, false });
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    for (int i = 0; i < 24; ++i)      // recartilhado
    {
        const float t = angle + juce::MathConstants<float>::twoPi * (float) i / 24.0f;
        g.setColour (juce::Colours::white.withAlpha (0.13f));
        g.drawLine ({ c.getPointOnCircumference (r * 0.82f, t), c.getPointOnCircumference (r * 0.98f, t) }, 2.0f);
    }
    const float cr = r * 0.66f;
    g.setGradientFill ({ juce::Colour (0xfff2f2f0), c.x - cr, c.y - cr, juce::Colour (0xff77777c), c.x + cr, c.y + cr, false });
    g.fillEllipse (c.x - cr, c.y - cr, 2 * cr, 2 * cr);
    g.setColour (ink);
    g.drawLine ({ c.getPointOnCircumference (cr * 0.25f, angle), c.getPointOnCircumference (cr * 0.95f, angle) }, 3.0f);
    if (s.hasKeyboardFocus (true))
    {
        g.setColour (juce::Colours::orange);
        g.drawEllipse (c.x - r - 4, c.y - r - 4, 2 * r + 8, 2 * r + 8, 1.5f);
    }
}

void TempleLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    const auto r = b.getLocalBounds().toFloat().withSizeKeepingCentre (24, 38);
    const bool on = b.getToggleState();
    g.setColour (juce::Colour (0xff77777c));
    g.fillRoundedRectangle (r.withSizeKeepingCentre (22, 22), 11);
    const float tipY = on ? r.getY() : r.getBottom();
    g.setGradientFill ({ juce::Colours::white, r.getX(), r.getCentreY(), juce::Colour (0xff66666b), r.getRight(), r.getCentreY(), false });
    g.drawLine (r.getCentreX(), r.getCentreY(), r.getCentreX(), tipY, 7.0f);
    g.fillEllipse (r.getCentreX() - 7, tipY - 7, 14, 14);
    g.setColour (on ? juce::Colour (0xffff5030) : juce::Colour (0xff40201c));
    g.fillEllipse (r.getRight() + 4, r.getCentreY() - 4, 8, 8);
}

/** Pedal/unidade na cadeia: clique seleciona, footswitch liga/desliga, arraste reordena. */
class Tile : public juce::Component, public juce::SettableTooltipClient
{
public:
    Tile (ToneTempleProcessor& p, int pathIn, int blockIn) : proc (p), path (pathIn), block (blockIn)
    {
        setTitle (juce::String (path == 0 ? "A " : "B ") + blocks()[(size_t) block].title);
    }
    bool isOn() const { return proc.apvts.getRawParameterValue (paramId (path, block, "on"))->load() > 0.5f; }
    juce::Rectangle<float> footswitch() const { return { (float) getWidth() / 2 - 15, (float) getHeight() - 40, 30, 30 }; }

    void paint (juce::Graphics& g) override
    {
        const auto& info = blocks()[(size_t) block];
        auto r = getLocalBounds().toFloat().reduced (3);
        juce::Colour base (info.colour);
        if (block == kAmp) base = juce::Colour (ampFace (model()).plate);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (2, 3), 8);
        g.setGradientFill ({ base.brighter (0.25f), r.getX(), r.getY(), base.darker (0.45f), r.getRight(), r.getBottom(), false });
        g.fillRoundedRectangle (r, 8);
        g.setColour (selected ? juce::Colours::orange : juce::Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (r, 8, selected ? 2.5f : 1.0f);

        const auto text = base.getPerceivedBrightness() > 0.55f ? ink : cream;
        g.setColour (text);
        g.setFont (font (13.0f, true));
        g.drawFittedText (block == kAmp ? ampFace (model()).name : info.title, getLocalBounds().reduced (8).removeFromTop (36),
                          juce::Justification::centred, 2);
        g.setFont (font (11.0f));
        g.drawFittedText (u8s (info.subtitle), 6, 44, getWidth() - 12, 14, juce::Justification::centred, 1);

        const bool on = isOn();
        const float cx = (float) getWidth() / 2;
        if (on) { g.setColour (juce::Colour (0x66ff4a2a)); g.fillEllipse (cx - 9, 61, 18, 18); }
        g.setColour (on ? juce::Colour (0xffff5030) : juce::Colour (0xff3a1c18));
        g.fillEllipse (cx - 5, 65, 10, 10);

        const auto f = footswitch();
        g.setGradientFill ({ juce::Colours::white, f.getX(), f.getY(), juce::Colour (0xff55555a), f.getRight(), f.getBottom(), false });
        g.fillEllipse (f);
        g.setColour (juce::Colour (0xff8a8a90));
        g.fillEllipse (f.reduced (7));
    }
    void mouseDown (const juce::MouseEvent& e) override { startX = getX(); dragged = false; onSwitch = footswitch().expanded (4).contains (e.position); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (std::abs (e.getDistanceFromDragStartX()) < 6) return;
        dragged = true;
        toFront (false);
        setTopLeftPosition (startX + e.getDistanceFromDragStartX(), getY());
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragged) { if (onDrop) onDrop (block, getBounds().getCentreX()); return; }
        if (onSwitch)
        {
            auto* p = proc.apvts.getParameter (paramId (path, block, "on"));
            p->beginChangeGesture();
            p->setValueNotifyingHost (isOn() ? 0.0f : 1.0f);
            p->endChangeGesture();
            repaint();
        }
        if (onSelect) onSelect (path, block);
    }
    int model() const { return juce::roundToInt (proc.apvts.getRawParameterValue (paramId (path, kAmp, "model"))->load()); }

    ToneTempleProcessor& proc;
    const int path, block;
    bool selected = false, dragged = false, onSwitch = false;
    int startX = 0;
    std::function<void (int, int)> onDrop, onSelect;
};

/** Painel de edição do bloco selecionado. */
class Panel : public juce::Component
{
public:
    Panel (ToneTempleProcessor& p, int pathIn, int blockIn) : path (pathIn), block (blockIn), proc (p)
    {
        const auto& info = blocks()[(size_t) block];
        for (const auto& s : info.params)
        {
            auto* c = controls.add (new Control (p.apvts, paramId (path, block, s.id), u8s (s.name), s.type));
            addAndMakeVisible (c);
        }
        if (block == kCab)
        {
            load.setButtonText ("Carregar IR (.wav)");
            load.onClick = [this] { chooseIr(); };
            addAndMakeVisible (load);
            irName.setJustificationType (juce::Justification::centredLeft);
            irName.setColour (juce::Label::textColourId, cream);
            addAndMakeVisible (irName);
        }
        refresh();
    }

    void refresh()
    {
        const int m = juce::roundToInt (proc.apvts.getRawParameterValue (paramId (path, kAmp, "model"))->load());
        const juce::Colour text = block == kAmp ? juce::Colour (ampFace (m).text)
                                : juce::Colour (blocks()[(size_t) block].colour).getPerceivedBrightness() > 0.55f ? ink : cream;
        for (auto* c : controls)
        {
            c->setColour (text);
            if (block == kAmp && c->getComponentID().endsWith ("presence")) c->setText (m == 1 ? "Cut" : "Presence");
            if (block == kAmp && c->getComponentID().endsWith ("_mid")) { c->setEnabled (m != 1); c->setAlpha (m != 1 ? 1.0f : 0.35f); }
        }
        if (block == kCab) irName.setText (proc.irName (path), juce::dontSendNotification);
        if (m != lastModel) { lastModel = m; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        const auto& info = blocks()[(size_t) block];
        auto r = getLocalBounds();
        const bool amp = block == kAmp;
        const juce::Colour shell (amp ? juce::Colour (ampFace (lastModel).tolex) : juce::Colour (0xff1d1a18));
        const juce::Colour plate (amp ? juce::Colour (ampFace (lastModel).plate) : juce::Colour (info.colour));
        g.setColour (shell);
        g.fillRoundedRectangle (r.toFloat(), 12);
        grain (g, r.reduced (4), 2600, 0.16f, 3.0f);
        auto face = r.reduced (14);
        g.setGradientFill ({ plate.brighter (0.18f), 0, (float) face.getY(), plate.darker (0.3f), 0, (float) face.getBottom(), false });
        g.fillRoundedRectangle (face.toFloat(), 7);
        grain (g, face.reduced (3), 1400, 0.10f, 42.0f);
        g.setColour (brass);
        g.drawRoundedRectangle (face.toFloat(), 7, 2.0f);
        for (float x : { (float) face.getX() + 14, (float) face.getRight() - 14 })
            for (float y : { (float) face.getY() + 14, (float) face.getBottom() - 14 })
                screw (g, x, y);
        g.setColour (amp ? juce::Colour (ampFace (lastModel).text) : plate.getPerceivedBrightness() > 0.55f ? ink : cream);
        g.setFont (font (22.0f, true));
        g.drawText (juce::String (path == 0 ? "A  -  " : "B  -  ") + (amp ? ampFace (lastModel).name : info.title),
                    face.reduced (34, 8).removeFromTop (30), juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (30, 22);
        area.removeFromTop (36);
        if (block == kCab)
        {
            auto bottom = area.removeFromBottom (34);
            load.setBounds (bottom.removeFromLeft (170).reduced (2));
            irName.setBounds (bottom.reduced (10, 0));
        }
        const int n = controls.size();
        const int cols = n <= 7 ? n : (n + 1) / 2, rows = n <= 7 ? 1 : 2;
        const int cw = juce::jmin (150, area.getWidth() / juce::jmax (1, cols)), ch = juce::jmin (128, area.getHeight() / rows);
        auto grid = area.withSizeKeepingCentre (cw * cols, ch * rows);
        for (int i = 0; i < n; ++i)
            controls[i]->setBounds (grid.getX() + (i % cols) * cw, grid.getY() + (i / cols) * ch, cw, ch);
    }

    const int path, block;

private:
    void chooseIr()
    {
        chooser = std::make_unique<juce::FileChooser> ("Escolha um impulse response", juce::File(), "*.wav;*.aif;*.aiff");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe = juce::Component::SafePointer<Panel> (this)] (const juce::FileChooser& fc)
            {
                const auto f = fc.getResult();
                if (safe == nullptr || f == juce::File()) return;
                if (! safe->proc.loadIr (safe->path, f))
                {
                    safe->irName.setText ("Arquivo invalido (use WAV/AIFF de ate 10 s)", juce::dontSendNotification);
                    return;
                }
                auto* use = safe->proc.apvts.getParameter (paramId (safe->path, kCab, "useir"));
                use->setValueNotifyingHost (1.0f);
                safe->refresh();
            });
    }
    ToneTempleProcessor& proc;
    juce::OwnedArray<Control> controls;
    juce::TextButton load;
    juce::Label irName;
    std::unique_ptr<juce::FileChooser> chooser;
    int lastModel = -1;
};

struct ToneTempleEditor::Content : juce::Component
{
    Content (ToneTempleProcessor& p) : proc (p)
    {
        for (const auto& s : globalSpecs())
        {
            auto* c = globals.add (new Control (p.apvts, s.id, u8s (s.name), s.type));
            c->setColour (cream);
            addAndMakeVisible (c);
        }
        for (int path = 0; path < 2; ++path)
            for (int b = 0; b < kNumBlocks; ++b)
            {
                auto* t = tiles[path].add (new Tile (p, path, b));
                t->setTooltip ("Clique para editar. Footswitch liga/desliga. Arraste para mudar a ordem.");
                t->onSelect = [this] (int pa, int bl) { select (pa, bl); };
                t->onDrop = [this, path] (int bl, int x) { drop (path, bl, x); };
                addAndMakeVisible (t);
            }
        select (0, kAmp);
    }

    juce::Rectangle<int> row (int path) const { return { 14, 108 + path * 142, W - 28, 134 }; }

    void select (int path, int block)
    {
        panel = std::make_unique<Panel> (proc, path, block);
        panel->setBounds (14, 396, W - 28, H - 410);
        addAndMakeVisible (*panel);
        for (auto& row_ : tiles)
            for (auto* t : row_) { t->selected = t->path == path && t->block == block; t->repaint(); }
    }

    void drop (int path, int block, int x)
    {
        auto order = proc.getOrder (path);
        std::vector<int> v (order.begin(), order.end());
        v.erase (std::remove (v.begin(), v.end(), block), v.end());
        const auto r = row (path);
        const int slot = juce::jlimit (0, (int) v.size(), (x - tileX (0)) / tileStep);
        v.insert (v.begin() + slot, block);
        std::copy (v.begin(), v.end(), order.begin());
        proc.setOrder (path, order);
        juce::ignoreUnused (r);
        layoutTiles();
    }

    static constexpr int tileStep = 104;
    static int tileX (int slot) { return 140 + slot * tileStep; }

    void layoutTiles()
    {
        for (int path = 0; path < 2; ++path)
        {
            const auto order = proc.getOrder (path);
            for (int slot = 0; slot < kNumBlocks; ++slot)
                tiles[path][order[(size_t) slot]]->setBounds (tileX (slot), row (path).getY() + 6, tileStep - 6, 122);
        }
    }

    void resized() override
    {
        // topo: entrada, input, cadeia, output
        globals[0]->setBounds (250, 26, 160, 54);
        globals[1]->setBounds (420, 8, 90, 92);
        globals[3]->setBounds (520, 26, 160, 54);
        globals[8]->setBounds (690, 20, 120, 66);
        globals[2]->setBounds (W - 110, 8, 90, 92);
        for (int path = 0; path < 2; ++path)
        {
            const auto r = row (path);
            globals[4 + 2 * path]->setBounds (r.getX() + 2, r.getY() + 20, 60, 100);
            globals[5 + 2 * path]->setBounds (r.getX() + 62, r.getY() + 20, 60, 100);
        }
        layoutTiles();
    }

    void paint (juce::Graphics& g) override
    {
        // fundo de madeira
        g.setGradientFill ({ juce::Colour (0xff4a2e1c), 0, 0, juce::Colour (0xff23150c), (float) W, (float) H, false });
        g.fillAll();
        grain (g, getLocalBounds(), 3200, 0.10f, 90.0f);

        auto top = juce::Rectangle<int> (14, 10, W - 28, 90);
        g.setColour (juce::Colour (0xff15110f));
        g.fillRoundedRectangle (top.toFloat(), 10);
        g.setColour (brass);
        g.drawRoundedRectangle (top.toFloat(), 10, 1.5f);
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 34.0f, juce::Font::bold)));
        g.drawText ("ToneTemple", 34, 24, 220, 44, juce::Justification::centredLeft);
        g.setFont (font (11.0f));
        g.drawText ("amps & effects", 36, 66, 200, 16, juce::Justification::centredLeft);

        const bool dual = proc.apvts.getRawParameterValue ("routing")->load() > 0.5f;
        for (int path = 0; path < 2; ++path)
        {
            const auto r = row (path).toFloat();
            g.setColour (juce::Colour (0xff111113).withAlpha (path == 0 || dual ? 0.82f : 0.45f));
            g.fillRoundedRectangle (r, 10);
            g.setColour (cream.withAlpha (path == 0 || dual ? 1.0f : 0.5f));
            g.setFont (font (14.0f, true));
            g.drawText (path == 0 ? "CADEIA A" : (dual ? "CADEIA B" : "CADEIA B (desligada)"),
                        (int) r.getX() + 8, (int) r.getY() + 3, 130, 18, juce::Justification::centredLeft);
        }
    }

    void refresh()
    {
        const bool dual = proc.apvts.getRawParameterValue ("routing")->load() > 0.5f;
        if (dual != lastDual) { lastDual = dual; repaint(); }
        for (auto* c : { globals[6], globals[7], globals[8] }) { c->setEnabled (dual); c->setAlpha (dual ? 1.0f : 0.4f); }
        for (auto* t : tiles[1]) t->setAlpha (dual ? 1.0f : 0.45f);
        for (auto& row_ : tiles)
            for (auto* t : row_) t->repaint();
        if (! juce::Component::isMouseButtonDownAnywhere()) layoutTiles();   // reflete estado recarregado pelo host
        if (panel != nullptr) panel->refresh();
    }

    ToneTempleProcessor& proc;
    juce::OwnedArray<Control> globals;
    juce::OwnedArray<Tile> tiles[2];
    std::unique_ptr<Panel> panel;
    juce::TooltipWindow tooltips { this, 700 };
    bool lastDual = false;
};

ToneTempleEditor::ToneTempleEditor (ToneTempleProcessor& p) : juce::AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    content = std::make_unique<Content> (p);
    content->setLookAndFeel (&look);
    content->setSize (W, H);
    addAndMakeVisible (*content);
    limits.setFixedAspectRatio ((double) W / H);
    limits.setSizeLimits (W * 7 / 10, H * 7 / 10, W * 2, H * 2);
    setConstrainer (&limits);
    setResizable (true, true);
    setSize (W, H);
    content->refresh();
    startTimerHz (15);
}

ToneTempleEditor::~ToneTempleEditor()
{
    stopTimer();
    content->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void ToneTempleEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }
void ToneTempleEditor::resized()
{
    content->setTransform (juce::AffineTransform::scale ((float) getWidth() / W, (float) getHeight() / H));
}
void ToneTempleEditor::select (int path, int block) { content->select (path, block); content->refresh(); }
void ToneTempleEditor::timerCallback() { content->refresh(); }
