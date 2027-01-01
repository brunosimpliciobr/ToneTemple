#pragma once
#include "PluginProcessor.h"

/** Visual esqueumórfico: knobs com volume, chapas metálicas, tolex e pedais. */
struct TempleLook : juce::LookAndFeel_V4
{
    TempleLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class Tile;
class Panel;

class ToneTempleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ToneTempleEditor (ToneTempleProcessor&);
    ~ToneTempleEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void select (int path, int block);

private:
    struct Content;
    void timerCallback() override;
    ToneTempleProcessor& proc;
    TempleLook look;
    std::unique_ptr<Content> content;
    juce::ComponentBoundsConstrainer limits;
};
