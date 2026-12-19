#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "Pack.h"
#include <array>
#include <atomic>

namespace soju
{
struct Voice
{
    const Zone* zone = nullptr;
    int note = -1;
    double pos = 0, inc = 1;
    float gain = 0, panL = 1, panR = 1;
    bool held = false, sustained = false;
    uint64_t age = 0;
    juce::ADSR env;
    float stealFade = 1.0f, stealStep = 0.0f;
    // tempo sync
    double vt = 0;             // position on the recording's own timeline (frames), advances with the host tempo
    int slice = -1;            // slice mode: current slice
    double prevPos = 0;        // slice mode: tail of the previous slice, faded out
    float xf = 0, gate = 1;
    double gpos[2] { 0, 0 };   // granular mode: two overlapping grains
    int gage[2] { 0, 0 }, gnext = 0, gcount = 0;
    bool gon[2] { false, false };
    int xpose = 0;             // semitones, for keys that borrow a fixed-pitch zone
    bool tail = false; int tfade = 0;   // slice mode at slower tempos: the hit's tail is stretched to fill the gap
    double glim[2] { 1e300, 1e300 };
    bool keep = false;         // pitched far above its sample: keep the sample's own timing, shift only the pitch
    bool active() const { return zone != nullptr; }
};

class SojuProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SojuProcessor();
    ~SojuProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "soju"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // browsing (message thread)
    void rescanPacks();
    const std::vector<juce::File>& packFolders() const { return packs; }
    const Pack* currentPack() const { return pack.get(); }
    int currentPatchIndex() const { return patchIndex; }
    const Patch* activePatchForTests() const { return active.get(); }
    int patchCount() const { return pack ? (int) pack->patches.size() : 0; }
    juce::String currentPatchName() const;
    void selectPack (int packIdx, int patch = 0, bool applyDefaults = true);
    void selectPatch (int index, bool applyDefaults = true);
    void stepPatch (int delta);
    bool isLoading() const { return loading.load(); }

    juce::AudioProcessorValueTreeState params;
    std::function<void()> onPatchChanged; // called on message thread

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    void startVoice (int note, int vel, int sampleOffset = 0);
    void stopNote (int note);
    void renderVoices (juce::AudioBuffer<float>&, int start, int num);
    void updateFx();

    juce::AudioFormatManager formats;
    std::vector<juce::File> packs;
    std::shared_ptr<Pack> pack;
    int patchIndex = 0;

    // patch hand-off between threads
    std::shared_ptr<const Patch> active, pending, retired;
    juce::SpinLock swapLock;
    std::atomic<bool> hasPending { false }, loading { false }, notifyLoaded { false }, applyDefaultsOnLoad { false };
    std::atomic<float> hostBpm { 120.0f };
    std::atomic<bool> hostKnown { false };
    bool hostPlaying = false;
    double blockPpq = 0;
    juce::ThreadPool loader { 1 };

    std::array<Voice, 32> voices;
    uint64_t ageCounter = 0;
    bool sustainPedal = false;
    float bend = 0.0f; // semitones
    double sr = 44100.0;

    // fx
    juce::dsp::StateVariableTPTFilter<float> hp, lp;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0;
    float fbState[2] { 0, 0 };
    juce::SmoothedValue<float> cutoff, echoWet, chorusMix;
    juce::AudioBuffer<float> wetBuf;

    std::atomic<float>* pTone; std::atomic<float>* pAttack; std::atomic<float>* pRelease;
    std::atomic<float>* pMotion; std::atomic<float>* pEcho; std::atomic<float>* pSpace; std::atomic<float>* pVolume;
    std::atomic<float>* pSync;
public:
    bool syncOn() const { return pSync->load() > 0.5f; }
    float tempo() const { return hostBpm.load(); }
    bool tempoFromHost() const { return hostKnown; }
    void toggleSync() { if (auto* p = params.getParameter ("sync")) p->setValueNotifyingHost (syncOn() ? 0.0f : 1.0f); }
    bool patchHasLoops() const { return loopsInPatch.load(); }
private:
    std::atomic<bool> loopsInPatch { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SojuProcessor)
};
} // namespace soju
