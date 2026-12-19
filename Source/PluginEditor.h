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

// Interactive 5x7 Arturia/MicroFreak Mod Matrix grid component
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
    void setEngineIndex (int idx) { if (engineIdx != idx) { engineIdx = idx; repaint(); } }
    void clearAll();
    juce::String readoutText() const;

private:
    bool hitCell (juce::Point<int> p, int& src, int& dst) const noexcept;
    float getDepth (int src, int dst) const;
    void setDepth (int src, int dst, float val);
    const char* destName (int dst) const noexcept;

    SojuProcessor& proc;
    juce::Colour accent { 0xffffb35c };
    int engineIdx = 0;
    int selSrc = -1, selDst = -1;
    int dragSrc = -1, dragDst = -1;
    int dragStartY = 0;
    float dragStartVal = 0.0f;
};

// Matte-black minimal Arturia-style workspace (always open at 880 x 520).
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

    void setTabForTests (int tab);

    static constexpr int W = 880, H = 520;

private:
    void timerCallback() override;
    void showPatchMenu();
    void showPackMenu();
    void updateTabVisibility();
    void setParamChoice (const char* id, int idx);
    int getParamChoice (const char* id) const;
    void setParamInt (const char* id, int val);
    int getParamInt (const char* id) const;
    void toggleBoolParam (const char* id);
    bool getBoolParam (const char* id) const;
    void setupKnob (juce::Slider& s, const char* paramId, double defaultVal, bool alwaysVisible);
    juce::String toneText() const;
    juce::String timeText (float sec) const;
    void paintHeader (juce::Graphics& g);
    void paintMeter (juce::Graphics& g);
    void paintUpperDeck (juce::Graphics& g);
    void paintWaveformScope (juce::Graphics& g, juce::Rectangle<float> r);
    void paintFilterScope (juce::Graphics& g, juce::Rectangle<float> r);
    void paintLowerDeck (juce::Graphics& g);
    void paintMatrixTab (juce::Graphics& g);
    void paintModTab (juce::Graphics& g);
    void paintCycEnvScope (juce::Graphics& g, juce::Rectangle<float> r);
    void paintArpTab (juce::Graphics& g);

    SojuProcessor& proc;
    KnobLook look;

    // Upper deck always-visible knobs (declared before attachments so attachments destroy first)
    juce::Slider kP1, kP2, kP3;
    juce::Slider kTone, kRes, kFEnv;
    juce::Slider kAttack, kRelease, kMotion, kEcho, kSpace;

    // Lower deck tab knobs
    juce::Slider kCRise, kCFall, kCShape, kCAmt, kLRate;
    juce::Slider kGlide, kVolume;
    juce::Slider kArpGate, kArpSpice;
    ModMatrixGrid matrixGrid;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    // Header hit regions
    juce::Rectangle<int> packArea  { 90, 9, 174, 28 },
                         prevArea  { 276, 9, 28, 28 },
                         nameArea  { 308, 7, 254, 32 },
                         nextArea  { 566, 9, 28, 28 },
                         syncArea  { 652, 9, 130, 28 },
                         meterArea { 792, 7, 74, 32 };

    bool hoverName = false, hoverPack = false, hoverSync = false;
    float shownTempo = 0.0f;
    float shownPeakL = 0.0f, shownPeakR = 0.0f;
    float shownModLvl[kModSources] {};
    int shownVoices = 0, shownArpStep = -1, shownEngine = -1;
    bool shownSync = true, shownLoops = false;
    juce::String shownName;

    // Cached waveform preview (updated on message thread in refresh())
    std::array<float, Patch::kWaveBins> waveBins {};
    float waveLoopS = -1.0f, waveLoopE = -1.0f;
    bool hasWave = false;
    float animPhase = 0.0f;

    int activeTab = 0; // 0=Mod Matrix (default open), 1=Cyc Env & LFO, 2=Arp & Spice
    uint32_t diceRng = 0x51a7beefu;
};

class SojuEditor : public juce::AudioProcessorEditor
{
public:
    explicit SojuEditor (SojuProcessor&);
    ~SojuEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff08080a)); }
    void setTabForTests (int tab);

private:
    SojuProcessor& proc;
    Panel panel;
};
} // namespace soju
