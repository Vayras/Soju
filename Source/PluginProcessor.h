#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "Pack.h"
#include "MicroFreakDsp.h"
#include <array>
#include <atomic>

namespace soju
{
struct Voice
{
    static constexpr int kMaxGrains = 4;

    const Zone* zone = nullptr;
    int note = -1;
    double pos = 0, inc = 1;
    double curPitchNote = 60.0, targetPitchNote = 60.0;
    float detuneSemitones = 0.0f;
    float gain = 0, panL = 1, panR = 1;
    float lastEnv = 0.0f;
    float lastVelNorm = 1.0f;
    float keyVelBi = 0.0f;
    bool held = false, sustained = false;
    uint64_t age = 0;
    juce::ADSR env;
    float stealFade = 1.0f, stealStep = 0.0f;
    // tempo sync & granular state
    double vt = 0;             // position on the recording's own timeline (frames)
    bool vtEnded = false;      // one-shot synced zone reached end; wait for ringing tails
    int slice = -1;            // slice mode: current slice
    double prevPos = 0;        // slice mode: tail of the previous slice, faded out
    float xf = 0, gate = 1;
    double gpos[kMaxGrains] { 0, 0, 0, 0 };
    int gage[kMaxGrains] { 0, 0, 0, 0 };
    int glen[kMaxGrains] { 1024, 1024, 1024, 1024 };
    float gpanL[kMaxGrains] { 1, 1, 1, 1 };
    float gpanR[kMaxGrains] { 1, 1, 1, 1 };
    float gpitch[kMaxGrains] { 1, 1, 1, 1 };
    bool gon[kMaxGrains] { false, false, false, false };
    double glim[kMaxGrains] { 1e300, 1e300, 1e300, 1e300 };
    int gnext = 0, gcount = 0;
    int xpose = 0;             // semitones, for keys that borrow a fixed-pitch zone
    bool tail = false; int tfade = 0;   // slice mode at slower tempos
    bool keep = false;         // pitched far above its sample: keep natural timing
    bool sampleLoopInit = false;
    int sLoopStart = 0, sLoopEnd = 0;
    double scanPos = 0.0;
    int playDir = 1;           // +1 forward, -1 reverse (Ping-Pong toggles at boundaries)
    int pingToggle = 0;        // alternates grain direction in granular Ping-Pong
    bool useStretch = false;   // true only while renderClassicVoice advances v.vt
    bool stretching = false;   // latched once the stretcher has run for this note
    bool unity = false;        // host tempo matches the recording: plain playback, no stretcher
    bool ginit = false;        // unsliced stretch: opening grain pair is in place
    bool gdie = false;         // slice mode: grains of the previous slice are fading out with xf
    float dgLast = 1.0f;       // slice mode: current gain of the direct stream
    float prevG = 1.0f;        // slice mode: gain the outgoing direct stream had at the handoff
    double lastGrainPos = 0.0; // newest active grain position for UI playhead telemetry
    VoiceSvf filter;           // optional per-voice 12 dB/oct SVF
    uint32_t rng = 0x9e3779b9u;
    bool active() const { return zone != nullptr; }
};

struct VoiceRenderCtx
{
    EngineMode engine = EngineMode::Classic;
    float modP1 = 0.0f, modP2 = 0.0f, modP3 = 0.0f;
    float modPitchSemi = 0.0f, glideSec = 0.0f;
    int octaveSemi = 0;
    VoiceMode vmode = VoiceMode::Poly;
    PlayDir playDirMode = PlayDir::Forward;
    bool polyFilt = false;
    FilterType ftype = FilterType::LP;
    float baseCut = 20000.0f, fenvAmt = 0.0f, modCutOct = 0.0f;
    float resBase01 = 0.0f, resModSum = 0.0f, targetQ = 0.707f;
    float keyTrack01 = 0.0f;
    float envPeak = 0.0f, lastKeyVel = 0.0f;
    float mat[kModSources][kModDests] {};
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
    void setActivePatchForTests (std::shared_ptr<const Patch> p);
    int patchCount() const { return pack ? (int) pack->patches.size() : 0; }
    juce::String currentPatchName() const;
    void selectPack (int packIdx, int patch = 0, bool applyDefaults = true);
    void selectPatch (int index, bool applyDefaults = true);
    void stepPatch (int delta);
    bool isLoading() const { return loading.load(); }
    bool loadUserSample (const juce::File& file, int forcedRoot = -1);
    bool hasCustomSample() const { const juce::ScopedLock sl (stateLock); return customSamplePath.isNotEmpty(); }
    juce::String getCustomSamplePath() const { const juce::ScopedLock sl (stateLock); return customSamplePath; }
    int getUserSampleRoot() const noexcept { return customSampleRoot.load (std::memory_order_relaxed); }
    void setUserSampleRoot (int midiNote);

    // user presets & A/B compare
    static juce::File userPresetsFolder();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& file);
    std::vector<juce::File> listUserPresets() const;
    void switchAbSlot (int slot);
    int currentAbSlot() const noexcept { return activeAbSlot; }

    // status / UI helpers
    bool syncOn() const { return pSync->load() > 0.5f; }
    float tempo() const { return hostBpm.load(); }
    bool tempoFromHost() const { return hostKnown.load(); }
    void setInternalBpm (float bpm) { if (! hostKnown.load()) hostBpm.store (juce::jlimit (40.0f, 240.0f, bpm), std::memory_order_relaxed); }
    void toggleSync() { if (auto* p = params.getParameter ("sync")) p->setValueNotifyingHost (syncOn() ? 0.0f : 1.0f); }
    bool patchHasLoops() const { return loopsInPatch.load(); }
    bool isFreakActive() const;
    float getModSourceLevel (int s) const noexcept { return (s >= 0 && s < kModSources) ? uiModSrc[(size_t) s].load (std::memory_order_relaxed) : 0.0f; }
    float getModDestOffset (int d) const noexcept { return (d >= 0 && d < kModDests) ? uiModDest[(size_t) d].load (std::memory_order_relaxed) : 0.0f; }
    int getArpStep() const noexcept { return uiArpStep.load (std::memory_order_relaxed); }
    float getPeakL() const noexcept { return uiPeakL.load (std::memory_order_relaxed); }
    float getPeakR() const noexcept { return uiPeakR.load (std::memory_order_relaxed); }
    float getPlayPos() const noexcept { return uiPlayPos.load (std::memory_order_relaxed); }
    int getActiveVoiceCount() const noexcept { return uiActiveVoices.load (std::memory_order_relaxed); }
    bool getWaveformPreview (std::array<float, Patch::kWaveBins>& out, float& loopStart01, float& loopEnd01) const;

    static juce::String modParamId (int src, int dst) { return "mod_" + juce::String (src) + "_" + juce::String (dst); }

    juce::AudioProcessorValueTreeState params;
    std::function<void()> onPatchChanged; // called on message thread

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    void handleNoteOn (int note, int vel, int sampleOffset);
    void handleNoteOff (int note);
    void handleAllNotesOff (bool immediate);
    void startVoice (int note, int vel, int sampleOffset = 0, bool legato = false);
    void stopNote (int note);
    void renderVoices (juce::AudioBuffer<float>&, int start, int num, const VoiceRenderCtx&);
    void renderClassicVoice (Voice&, float* L, float* R, int num, bool sync, float host,
                             float decS, float susL, float relS, float fineSemi, double glideCoeff,
                             const VoiceRenderCtx&);
    void renderSampleVoice (Voice&, float* L, float* R, int num,
                            float decS, float susL, float relS, double glideCoeff,
                            const VoiceRenderCtx&);
    void renderGranularVoice (Voice&, float* L, float* R, int num,
                              float decS, float susL, float relS, double glideCoeff, float hostBpm,
                              const VoiceRenderCtx&);
    Voice* pickVoice (int voiceHint = 0);
    int heldPhysicalNotes() const;
    void selectPackByName (const juce::String& packName, int patch);

    juce::AudioFormatManager formats;
    mutable juce::CriticalSection stateLock;
    std::vector<juce::File> packs;
    std::shared_ptr<Pack> pack;
    int patchIndex = 0;
    juce::String customSamplePath;
    juce::String customSampleName;
    std::atomic<int> customSampleRoot { 60 };
    juce::MemoryBlock abSlot[2];
    int activeAbSlot = 0;

    // patch hand-off between threads
    std::shared_ptr<const Patch> active, pending, retired;
    std::atomic<bool> hasPending { false }, loading { false }, notifyLoaded { false }, applyDefaultsOnLoad { false };
    std::atomic<float> hostBpm { 120.0f };
    std::atomic<bool> hostKnown { false };
    juce::ThreadPool loader { 1 };
    std::shared_ptr<std::atomic<bool>> aliveFlag { std::make_shared<std::atomic<bool>> (true) };

    std::array<Voice, 32> voices;
    uint64_t ageCounter = 0;
    bool sustainPedal = false;
    float bend = 0.0f; // normalized -1..+1
    double sr = 44100.0;
    float modWheel = 0.0f;
    float aftertouch = 0.0f;
    float ccCutOct = 0.0f;
    float ccResAdd = 0.0f;
    float lastKeyVel = 0.0f;
    int lastMonoNote = -1;
    std::array<int, 16> monoStack {};
    int monoStackSize = 0;

    // MicroFreak modulators & arp
    CyclingEnv cycEnv;
    ModLfo modLfo;
    Arpeggiator arp;
    bool prevArpOn = false;
    std::array<std::atomic<float>, kModSources> uiModSrc {};
    std::array<std::atomic<float>, kModDests> uiModDest {};
    std::atomic<int> uiArpStep { 0 };
    std::atomic<float> uiPeakL { 0.0f }, uiPeakR { 0.0f }, uiPlayPos { -1.0f };
    std::atomic<int> uiActiveVoices { 0 };
    mutable juce::SpinLock swapLock;
    float driveCur = 0.0f;
    float crushHold[2] { 0.0f, 0.0f };
    int crushCounter = 0;

    // fx
    juce::dsp::StateVariableTPTFilter<float> hp, lp;
    FilterType lastFilterType = FilterType::LP;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuf;
    int delayWrite = 0;
    float fbState[2] { 0, 0 };
    float tiltState[2] { 0, 0 };
    float curModP1 = 0.0f;
    float lastSpaceParam = -1.0f;
    float lastChorusMix = -1.0f;
    int reverbTailSamples = 0;
    int echoTailSamples = 0;
    juce::SmoothedValue<float> cutoff, echoWet, chorusMix, delaySampsL, delaySampsR, resSmooth, pressSmooth, tiltSmooth;
    float outputGain = 1.0f, outputRecovery = 0.0f;
    int outputHold = 0, outputHoldLength = 0;
    juce::SmoothedValue<float> driveSmooth, volSmooth, ccCutSmooth, ccResSmooth;

    // Cached raw parameter pointers (existing + ADSR)
    std::atomic<float>* pTone = nullptr;
    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pDecay = nullptr;
    std::atomic<float>* pSustain = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pMotion = nullptr;
    std::atomic<float>* pEcho = nullptr;
    std::atomic<float>* pSpace = nullptr;
    std::atomic<float>* pVolume = nullptr;
    std::atomic<float>* pSync = nullptr;

    // Cached raw parameter pointers (MicroFreak)
    std::atomic<float>* pEngine = nullptr;
    std::atomic<float>* pP1 = nullptr;
    std::atomic<float>* pP2 = nullptr;
    std::atomic<float>* pP3 = nullptr;
    std::atomic<float>* pFType = nullptr;
    std::atomic<float>* pRes = nullptr;
    std::atomic<float>* pFEnv = nullptr;
    std::atomic<float>* pVMode = nullptr;
    std::atomic<float>* pGlide = nullptr;
    std::atomic<float>* pOct = nullptr;
    std::atomic<float>* pCMode = nullptr;
    std::atomic<float>* pCRise = nullptr;
    std::atomic<float>* pCFall = nullptr;
    std::atomic<float>* pCShape = nullptr;
    std::atomic<float>* pCAmt = nullptr;
    std::atomic<float>* pLShape = nullptr;
    std::atomic<float>* pLRate = nullptr;
    std::atomic<float>* pLSync = nullptr;
    std::atomic<float>* pArpOn = nullptr;
    std::atomic<float>* pArpHold = nullptr;
    std::atomic<float>* pArpMode = nullptr;
    std::atomic<float>* pArpRate = nullptr;
    std::atomic<float>* pArpOct = nullptr;
    std::atomic<float>* pArpGate = nullptr;
    std::atomic<float>* pArpSpice = nullptr;
    std::atomic<float>* pArpDice = nullptr;
    std::atomic<float>* pPolyFilt = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pDMode = nullptr;
    std::atomic<float>* pPlayDir = nullptr;
    std::atomic<float>* pKeyTrk = nullptr;
    std::atomic<float>* pBend = nullptr;
    std::array<std::array<std::atomic<float>*, kModDests>, kModSources> pMod {};

    std::atomic<bool> loopsInPatch { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SojuProcessor)
};
} // namespace soju
