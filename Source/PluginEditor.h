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

// Interactive 5x7 MicroFreak Mod Matrix grid component
class ModMatrixGrid : public juce::Component
{
public:
    explicit ModMatrixGrid (SojuProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    void setAccent (juce::Colour c) { accent = c; repaint(); }
    void clearAll();
    juce::String readoutText() const;

private:
    bool hitCell (juce::Point<int> p, int& src, int& dst) const noexcept;
    float getDepth (int src, int dst) const;
    void setDepth (int src, int dst, float val);

    SojuProcessor& proc;
    juce::Colour accent { 0xffffb35c };
    int selSrc = -1, selDst = -1;
    int dragSrc = -1, dragDst = -1;
    int dragStartY = 0;
    float dragStartVal = 0.0f;
};

// Everything is laid out at fixed 812 x 270 (compact) or 812 x 560 (expanded) and scaled uniformly.
class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel (SojuProcessor&);
    ~Panel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void refresh();

    bool isExpanded() const noexcept { return expanded; }
    int currentHeight() const noexcept { return expanded ? H_EXP : H; }
    void setDrawerStateForTests (bool exp, int tab);

    std::function<void (bool)> onToggleExpand;

    static constexpr int W = 812, H = 270, H_EXP = 560;

private:
    void timerCallback() override;
    void showPatchMenu();
    void showPackMenu();
    void updateDrawerVisibility();
    void setParamChoice (const char* id, int idx);
    int getParamChoice (const char* id) const;
    void setParamInt (const char* id, int val);
    int getParamInt (const char* id) const;
    void toggleBoolParam (const char* id);
    bool getBoolParam (const char* id) const;
    void setupDrawerKnob (juce::Slider& s, const char* paramId, double defaultVal);
    juce::String valueText (int knob) const;
    void paintMeter (juce::Graphics& g);
    void paintDrawer (juce::Graphics& g);
    void paintEngineTab (juce::Graphics& g);
    void paintWaveformOled (juce::Graphics& g, juce::Rectangle<float> r);
    void paintFilterModTab (juce::Graphics& g);
    void paintFilterCurveOled (juce::Graphics& g, juce::Rectangle<float> r);
    void paintCycEnvOled (juce::Graphics& g, juce::Rectangle<float> r);
    void paintMatrixTab (juce::Graphics& g);
    void paintArpTab (juce::Graphics& g);

    SojuProcessor& proc;
    KnobLook look;

    // Top panel 6 main knobs
    std::array<juce::Slider, 6> knobs;

    // Drawer knobs (declared before attachments so attachments destroy first)
    juce::Slider kP1, kP2, kP3, kGlide;
    juce::Slider kRes, kFEnv, kCRise, kCFall, kCShape, kCAmt, kLRate;
    juce::Slider kArpGate, kArpSpice;
    ModMatrixGrid matrixGrid;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    // Top deck hit regions
    juce::Rectangle<int> packArea  { 94, 15, 178, 34 },
                         nameArea  { 282, 8, 314, 48 },
                         prevArea  { 604, 16, 30, 32 },
                         nextArea  { 638, 16, 30, 32 },
                         meterArea { 726, 12, 68, 40 },
                         freakArea { 572, 244, 82, 22 },
                         syncArea  { 662, 244, 130, 22 };

    int hoverKnob = -1, dragKnob = -1;
    bool hoverName = false, hoverPack = false, hoverSync = false, hoverFreak = false;
    float shownTempo = 0.0f;
    float shownPeakL = 0.0f, shownPeakR = 0.0f;
    int shownVoices = 0;
    bool shownSync = true, shownLoops = false;
    juce::String shownName;

    // Cached waveform preview (updated on message thread in refresh())
    std::array<float, Patch::kWaveBins> waveBins {};
    float waveLoopS = -1.0f, waveLoopE = -1.0f;
    bool hasWave = false;
    float animPhase = 0.0f;

    bool expanded = false;
    int activeTab = 0; // 0=Engine, 1=Filter&Mod, 2=Matrix, 3=Arp
    uint32_t diceRng = 0x51a7beefu;
};

class SojuEditor : public juce::AudioProcessorEditor
{
public:
    explicit SojuEditor (SojuProcessor&);
    ~SojuEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0a0b0f)); }
    void setDrawerStateForTests (bool expanded, int tab);

private:
    void applyPanelSize (bool expanded);

    SojuProcessor& proc;
    Panel panel;
};
} // namespace soju
