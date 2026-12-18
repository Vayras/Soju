#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace soju
{
class KnobLook : public juce::LookAndFeel_V4
{
public:
    juce::Colour accent { 0xffffb35c };
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
};

// Everything is laid out at a fixed 812 x 270 and scaled as a whole when the window is resized.
class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel (SojuProcessor&);
    ~Panel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void refresh();

    static constexpr int W = 812, H = 270;

private:
    void timerCallback() override;
    void showPatchMenu();
    void showPackMenu();
    juce::String valueText (int knob) const;

    SojuProcessor& proc;
    KnobLook look;
    std::array<juce::Slider, 6> knobs;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::Rectangle<int> packArea { 92, 14, 190, 34 }, nameArea { 300, 8, 360, 46 }, prevArea { 668, 14, 34, 34 }, nextArea { 706, 14, 34, 34 },
                           syncArea { 662, 244, 132, 22 };
    int hoverKnob = -1, dragKnob = -1;
    bool hoverName = false, hoverPack = false, hoverSync = false;
    float shownTempo = 0; bool shownSync = true, shownLoops = false;
    juce::String shownName;
};

class SojuEditor : public juce::AudioProcessorEditor
{
public:
    explicit SojuEditor (SojuProcessor&);
    ~SojuEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0e1014)); }

private:
    SojuProcessor& proc;
    Panel panel;
};
} // namespace soju
