#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <set>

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

// Inline Preset Search, Favorites & User Presets overlay
class PresetBrowser : public juce::Component,
                      private juce::ListBoxModel,
                      private juce::TextEditor::Listener
{
public:
    struct Entry
    {
        juce::String label, category, packName;
        int packIdx = -1, patchIdx = -1;
        bool isUser = false, isFav = false;
        juce::File userFile;
    };

    struct PackPatchEntry
    {
        juce::String packName, patchName, category;
        int packIdx = -1, patchIdx = -1;
    };

    PresetBrowser (SojuProcessor&, std::set<juce::String>& favorites);
    ~PresetBrowser() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    void setAccent (juce::Colour c);
    void openWithFilter (int filterMode); // 0=PACK, 1=ALL, 2=FAV, 3=USER
    int getFilterMode() const noexcept { return filterMode; }
    void dismissFocus();
    void invalidateGlobalIndex() { globalIndexBuilt = false; }
    void rebuild();

    std::function<void()> onDismiss;
    std::function<void()> onFavoritesChanged;

private:
    void ensureGlobalIndex();
    void commitSavePreset();
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void textEditorTextChanged (juce::TextEditor&) override { if (! savePromptMode) rebuild(); }
    void textEditorReturnKeyPressed (juce::TextEditor&) override { if (savePromptMode) commitSavePreset(); }
    void textEditorEscapeKeyPressed (juce::TextEditor&) override;

    SojuProcessor& proc;
    std::set<juce::String>& favs;
    juce::Colour accent { 0xffffb35c };
    int filterMode = 0; // 0=PACK, 1=ALL, 2=FAV, 3=USER
    bool savePromptMode = false;
    bool globalIndexBuilt = false;
    std::vector<PackPatchEntry> globalIndex;
    std::vector<Entry> rows;

    juce::TextEditor search;
    juce::ListBox list;
    juce::Rectangle<int> packRect { 12, 8, 48, 24 },
                         allRect  { 64, 8, 44, 24 },
                         favRect  { 112, 8, 54, 24 },
                         userRect { 170, 8, 52, 24 },
                         saveRect { 696, 8, 84, 24 },
                         closeRect{ 786, 8, 54, 24 };
};

// Matte-black minimal Arturia-style workspace (always open at 880 x 520).
class Panel : public juce::Component,
              public juce::FileDragAndDropTarget,
              private juce::Timer
{
public:
    explicit Panel (SojuProcessor&);
    ~Panel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void refresh();

    // FileDragAndDropTarget
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

    void setTabForTests (int tab);
    void setBrowserOpenForTests (bool open, int filterMode = 0);

    static constexpr int W = 880, H = 520, compactH = 314;
    std::function<void(int)> onHeightChanged;

private:
    void timerCallback() override;
    void showPackMenu();
    void toggleBrowser (int filterMode);
    void updateTabVisibility();
    void loadFavorites();
    void saveFavorites() const;
    juce::String currentFavKey() const;
    bool isCurrentFavorite() const;
    void toggleCurrentFavorite();
    void setParamChoice (const char* id, int idx);
    int getParamChoice (const char* id) const;
    void setParamInt (const char* id, int val);
    int getParamInt (const char* id) const;
    void toggleBoolParam (const char* id);
    bool getBoolParam (const char* id) const;
    void setParamValue (const char* id, float val);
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
    std::set<juce::String> favorites;

    // Upper deck always-visible knobs (declared before attachments so attachments destroy first)
    juce::Slider kP1, kP2, kP3;
    juce::Slider kTone, kRes, kFEnv, kKeyTrk;
    juce::Slider kAttack, kDecay, kSustain, kRelease, kMotion, kEcho, kSpace;

    // Lower deck tab knobs
    juce::Slider kCRise, kCFall, kCShape, kCAmt, kLRate;
    juce::Slider kDrive, kGlide, kVolume;
    juce::Slider kArpGate, kArpSpice;
    ModMatrixGrid matrixGrid;
    PresetBrowser presetBrowser;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    // Header hit regions
    juce::Rectangle<int> packArea  { 84, 9, 144, 28 },
                         prevArea  { 234, 9, 24, 28 },
                         nameArea  { 262, 7, 236, 32 },
                         nextArea  { 502, 9, 24, 28 },
                         favArea   { 530, 9, 24, 28 },
                         abARect   { 560, 9, 22, 28 },
                         abBRect   { 585, 9, 22, 28 },
                         syncArea  { 615, 9, 124, 28 },
                         userArea  { 745, 9, 42, 28 },
                         meterArea { 793, 7, 73, 32 };

    enum class DragTarget { None, WaveScope, FilterScope, InternalBpm };
    DragTarget dragTarget = DragTarget::None;
    juce::Point<int> dragStartPt;
    float dragStartA = 0.0f, dragStartB = 0.0f;

    bool hoverName = false, hoverPack = false, hoverSync = false, fileDragOver = false;
    float shownTempo = 0.0f;
    float shownPeakL = 0.0f, shownPeakR = 0.0f;
    float shownModLvl[kModSources] {};
    float shownModDest[kModDests] {};
    int shownVoices = 0, shownArpStep = -1, shownEngine = -1;
    bool shownSync = true, shownLoops = false;
    juce::String shownName;

    std::array<float, Patch::kWaveBins> waveBins {};
    float waveLoopS = -1.0f, waveLoopE = -1.0f;
    bool hasWave = false;
    float animPhase = 0.0f;

    int activeTab = -1; // 0=Mod Matrix, 1=Cyc Env & LFO, 2=Arp & Spice
    bool browserOpen = false;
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
    void setBrowserOpenForTests (bool open, int filterMode = 0);

private:
    SojuProcessor& proc;
    Panel panel;
    void fitPanel (int height);
};
} // namespace soju
