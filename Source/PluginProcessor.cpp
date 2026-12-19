#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

namespace soju
{
using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout SojuProcessor::layout()
{
    APVTS::ParameterLayout l;
    auto pct = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                                                            juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), def);
    };
    auto bipct = [] (const juce::String& id, const juce::String& name, float def)
    {
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                                                            juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), def);
    };

    // Original soju parameters (kept verbatim for preset/session compatibility)
    l.add (pct ("tone", "Tone", 100), pct ("attack", "Attack", 0), pct ("decay", "Decay", 50),
           pct ("sustain", "Sustain", 100), pct ("release", "Release", 30),
           pct ("motion", "Motion", 0), pct ("echo", "Echo", 0), pct ("space", "Space", 20));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                        juce::NormalisableRange<float> (-24.0f, 6.0f, 0.01f), 0.0f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "sync", 1 }, "Tempo Sync", true));

    // MicroFreak engine
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_engine", 1 }, "Engine",
                                                         juce::StringArray { "Classic", "Sample", "Scan Grains", "Cloud Grains", "Hit Grains" }, 0));
    l.add (pct ("mf_p1", "Engine Param 1", 0),
           pct ("mf_p2", "Engine Param 2", 50),
           pct ("mf_p3", "Engine Param 3", 50));

    // MicroFreak 12 dB/oct SVF filter
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_ftype", 1 }, "Filter Type",
                                                         juce::StringArray { "LP", "BP", "HP" }, 0));
    l.add (pct ("mf_res", "Resonance", 0));
    l.add (bipct ("mf_fenv", "Filter Env Amt", 0));

    // Voice mode & glide
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_vmode", 1 }, "Voice Mode",
                                                         juce::StringArray { "Poly", "Para", "Mono", "Unison" }, 0));
    l.add (pct ("mf_glide", "Glide", 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "mf_oct", 1 }, "Octave", -2, 2, 0));

    // Cycling envelope
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_cmode", 1 }, "Cycling Mode",
                                                         juce::StringArray { "Env", "Run", "Loop" }, 0));
    l.add (pct ("mf_crise", "Cycling Rise", 15),
           pct ("mf_cfall", "Cycling Fall", 45),
           pct ("mf_cshape", "Cycling Shape", 50),
           pct ("mf_camt", "Cycling Amount", 100));

    // LFO
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_lshape", 1 }, "LFO Shape",
                                                         juce::StringArray { "Sine", "Tri", "Saw", "Square", "S&H", "Random" }, 0));
    l.add (pct ("mf_lrate", "LFO Rate", 35));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mf_lsync", 1 }, "LFO Sync", true));

    // Arpeggiator + Spice & Dice
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mf_arp", 1 }, "Arp On", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mf_ahold", 1 }, "Arp Hold", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_amode", 1 }, "Arp Mode",
                                                         juce::StringArray { "Up", "Order", "Random", "Pattern" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_arate", 1 }, "Arp Rate",
                                                         juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "mf_aoct", 1 }, "Arp Octaves", 1, 4, 1));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mf_agate", 1 }, "Arp Gate",
                                                        juce::NormalisableRange<float> (10.0f, 100.0f, 0.1f), 60.0f));
    l.add (pct ("mf_aspice", "Arp Spice", 0));
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "mf_adice", 1 }, "Arp Dice", 0, 9999, 1));

    // Character / Waveshaper, Play Direction, Per-Voice Filter, Key Track, Bend Range
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mf_polyfilt", 1 }, "Poly Filter", false));
    l.add (pct ("mf_drive", "Drive", 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_dmode", 1 }, "Drive Mode",
                                                         juce::StringArray { "Warm", "Fold", "Crush" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_playdir", 1 }, "Play Direction",
                                                         juce::StringArray { "Forward", "Reverse", "Ping-Pong" }, 0));
    l.add (pct ("mf_keytrk", "Filter Key Track", 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mf_bend", 1 }, "Pitch Bend Range",
                                                         juce::StringArray { "2 st", "7 st", "12 st" }, 0));

    // 5x7 Mod Matrix
    for (int s = 0; s < kModSources; ++s)
        for (int d = 0; d < kModDests; ++d)
        {
            const juce::String id = modParamId (s, d);
            const juce::String nm = juce::String ("Mod ") + kModSourceNames[s] + " -> " + kModDestNames[d];
            l.add (bipct (id, nm, 0.0f));
        }
    return l;
}

SojuProcessor::SojuProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "soju", layout())
{
    formats.registerBasicFormats();
    pTone    = params.getRawParameterValue ("tone");
    pAttack  = params.getRawParameterValue ("attack");
    pDecay   = params.getRawParameterValue ("decay");
    pSustain = params.getRawParameterValue ("sustain");
    pRelease = params.getRawParameterValue ("release");
    pMotion  = params.getRawParameterValue ("motion");
    pEcho    = params.getRawParameterValue ("echo");
    pSpace   = params.getRawParameterValue ("space");
    pVolume  = params.getRawParameterValue ("volume");
    pSync    = params.getRawParameterValue ("sync");

    pEngine   = params.getRawParameterValue ("mf_engine");
    pP1       = params.getRawParameterValue ("mf_p1");
    pP2       = params.getRawParameterValue ("mf_p2");
    pP3       = params.getRawParameterValue ("mf_p3");
    pFType    = params.getRawParameterValue ("mf_ftype");
    pRes      = params.getRawParameterValue ("mf_res");
    pFEnv     = params.getRawParameterValue ("mf_fenv");
    pVMode    = params.getRawParameterValue ("mf_vmode");
    pGlide    = params.getRawParameterValue ("mf_glide");
    pOct      = params.getRawParameterValue ("mf_oct");
    pCMode    = params.getRawParameterValue ("mf_cmode");
    pCRise    = params.getRawParameterValue ("mf_crise");
    pCFall    = params.getRawParameterValue ("mf_cfall");
    pCShape   = params.getRawParameterValue ("mf_cshape");
    pCAmt     = params.getRawParameterValue ("mf_camt");
    pLShape   = params.getRawParameterValue ("mf_lshape");
    pLRate    = params.getRawParameterValue ("mf_lrate");
    pLSync    = params.getRawParameterValue ("mf_lsync");
    pArpOn    = params.getRawParameterValue ("mf_arp");
    pArpHold  = params.getRawParameterValue ("mf_ahold");
    pArpMode  = params.getRawParameterValue ("mf_amode");
    pArpRate  = params.getRawParameterValue ("mf_arate");
    pArpOct   = params.getRawParameterValue ("mf_aoct");
    pArpGate  = params.getRawParameterValue ("mf_agate");
    pArpSpice = params.getRawParameterValue ("mf_aspice");
    pArpDice  = params.getRawParameterValue ("mf_adice");
    pPolyFilt = params.getRawParameterValue ("mf_polyfilt");
    pDrive    = params.getRawParameterValue ("mf_drive");
    pDMode    = params.getRawParameterValue ("mf_dmode");
    pPlayDir  = params.getRawParameterValue ("mf_playdir");
    pKeyTrk   = params.getRawParameterValue ("mf_keytrk");
    pBend     = params.getRawParameterValue ("mf_bend");

    for (int s = 0; s < kModSources; ++s)
        for (int d = 0; d < kModDests; ++d)
            pMod[(size_t) s][(size_t) d] = params.getRawParameterValue (modParamId (s, d));

    volSmooth.setCurrentAndTargetValue (1.0f);
    cutoff.setCurrentAndTargetValue (22000.0f);
    resSmooth.setCurrentAndTargetValue (0.707f);

    rescanPacks();
    if (! packs.empty())
        selectPack (0, 0, true);
    startTimerHz (30);
}

SojuProcessor::~SojuProcessor()
{
    aliveFlag->store (false, std::memory_order_release);
    stopTimer();
    loader.removeAllJobs (true, 4000);
}

bool SojuProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet().isDisabled()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

bool SojuProcessor::getWaveformPreview (std::array<float, Patch::kWaveBins>& out, float& loopStart01, float& loopEnd01) const
{
    const juce::SpinLock::ScopedLockType sl (swapLock);
    if (! active || active->zones.empty())
    {
        out.fill (0.0f);
        loopStart01 = loopEnd01 = -1.0f;
        return false;
    }
    out = active->wavePreview;
    loopStart01 = active->waveLoopStart01;
    loopEnd01 = active->waveLoopEnd01;
    return true;
}

bool SojuProcessor::isFreakActive() const
{
    if (pEngine->load() > 0.5f || pFType->load() > 0.5f || pRes->load() > 0.5f
        || std::abs (pFEnv->load()) > 0.5f || pVMode->load() > 0.5f || pGlide->load() > 0.5f
        || std::abs (pOct->load()) > 0.5f || pArpOn->load() > 0.5f)
        return true;
    for (int s = 0; s < kModSources; ++s)
        for (int d = 0; d < kModDests; ++d)
            if (std::abs (pMod[(size_t) s][(size_t) d]->load()) > 0.5f)
                return true;
    return false;
}

void SojuProcessor::rescanPacks()
{
    auto root = defaultPacksFolder();
    root.createDirectory();
    packs = findPacks (root);
}

juce::String SojuProcessor::currentPatchName() const
{
    const juce::ScopedLock sl (stateLock);
    if (customSampleName.isNotEmpty())
        return customSampleName;
    if (pack && patchIndex >= 0 && patchIndex < (int) pack->patches.size())
        return pack->patches[(size_t) patchIndex].name;
    return {};
}

juce::File SojuProcessor::userPresetsFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("soju").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool SojuProcessor::saveUserPreset (const juce::String& name)
{
    const auto safe = juce::File::createLegalFileName (name.trim());
    if (safe.isEmpty()) return false;
    juce::MemoryBlock mb;
    getStateInformation (mb);
    auto file = userPresetsFolder().getChildFile (safe + ".sojupreset");
    return file.replaceWithData (mb.getData(), mb.getSize());
}

bool SojuProcessor::loadUserPreset (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb) || mb.getSize() == 0) return false;
    setStateInformation (mb.getData(), (int) mb.getSize());
    return true;
}

std::vector<juce::File> SojuProcessor::listUserPresets() const
{
    std::vector<juce::File> out;
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("soju").getChildFile ("Presets");
    if (! dir.isDirectory()) return out;
    for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.sojupreset"))
        out.push_back (f);
    std::sort (out.begin(), out.end(), [] (const auto& a, const auto& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return out;
}

void SojuProcessor::switchAbSlot (int slot)
{
    const int target = juce::jlimit (0, 1, slot);
    if (target == activeAbSlot) return;
    getStateInformation (abSlot[activeAbSlot]);
    activeAbSlot = target;
    if (abSlot[activeAbSlot].getSize() == 0)
        abSlot[activeAbSlot] = abSlot[1 - target];
    else
        setStateInformation (abSlot[activeAbSlot].getData(), (int) abSlot[activeAbSlot].getSize());
}

void SojuProcessor::setUserSampleRoot (int midiNote)
{
    const int clamped = juce::jlimit (24, 96, midiNote);
    juce::String pathCopy;
    {
        const juce::ScopedLock sl (stateLock);
        if (customSamplePath.isEmpty()) return;
        pathCopy = customSamplePath;
        customSampleRoot.store (clamped, std::memory_order_relaxed);
    }
    loadUserSample (juce::File (pathCopy), clamped);
}

bool SojuProcessor::loadUserSample (const juce::File& file, int forcedRoot)
{
    if (! file.existsAsFile()) return false;
    {
        const juce::ScopedLock sl (stateLock);
        customSamplePath = file.getFullPathName();
        customSampleName = file.getFileNameWithoutExtension();
    }
    loading = true;
    applyDefaultsOnLoad = false;
    loader.removeAllJobs (false, 0);
    loader.addJob ([this, file, forcedRoot]
    {
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (file));
        if (r == nullptr || r->lengthInSamples <= 16)
        {
            notifyLoaded = true;
            return;
        }
        const juce::int64 cap30s = (juce::int64) std::llround (juce::jlimit (8000.0, 192000.0, r->sampleRate) * 30.0);
        const int maxLen = (int) std::min<juce::int64> ((juce::int64) r->lengthInSamples, cap30s);
        const int ch = (int) juce::jmin (2u, r->numChannels);
        auto patch = std::make_shared<Patch>();
        patch->name = file.getFileNameWithoutExtension();
        patch->category = "USER SAMPLE";
        patch->gain = 0.9f;
        patch->velocity = 0.6f;

        Zone z;
        z.sampleRate = r->sampleRate;
        z.lo = 0; z.hi = 127; z.vlo = 0; z.vhi = 127;
        z.data.setSize (ch, maxLen);
        r->read (&z.data, 0, maxLen, 0, true, ch > 1);
        const int root = (forcedRoot >= 0 && forcedRoot <= 127) ? forcedRoot : detectSampleRootNote (z.data, z.sampleRate);
        z.root = root;
        customSampleRoot.store (root, std::memory_order_relaxed);
        tryAutoLoopZone (z);
        patch->zones.push_back (std::move (z));
        patch->buildKeymap();
        computeWavePreview (*patch);

        std::shared_ptr<const Patch> oldPending;
        {
            const juce::SpinLock::ScopedLockType sl (swapLock);
            oldPending = std::move (pending);
            pending = std::move (patch);
            hasPending.store (true, std::memory_order_release);
        }
    });
    if (onPatchChanged) onPatchChanged();
    return true;
}

void SojuProcessor::setActivePatchForTests (std::shared_ptr<const Patch> p)
{
    loader.removeAllJobs (true, 10000);   // a pack still loading must not replace the test patch later
    std::shared_ptr<const Patch> oldPending, oldRetired;
    {
        const juce::SpinLock::ScopedLockType sl (swapLock);
        oldPending = std::move (pending);
        oldRetired = std::move (retired);
        active = std::move (p);
        hasPending.store (false, std::memory_order_release);
        loopsInPatch = active && active->hasLoops;
        for (auto& v : voices) v.zone = nullptr;
    }
    // oldPending and oldRetired destroyed outside swapLock
}

void SojuProcessor::selectPack (int idx, int patch, bool applyDefaults)
{
    if (idx < 0 || idx >= (int) packs.size())
        return;
    if (auto p = Pack::open (packs[(size_t) idx]))
    {
        const int maxPatch = juce::jmax (0, (int) p->patches.size() - 1);
        {
            const juce::ScopedLock sl (stateLock);
            pack = std::move (p);
        }
        selectPatch (juce::jlimit (0, maxPatch, patch), applyDefaults);
    }
}

void SojuProcessor::selectPatch (int index, bool applyDefaults)
{
    std::shared_ptr<Pack> packRef;
    int i = 0;
    {
        const juce::ScopedLock sl (stateLock);
        if (! pack || pack->patches.empty())
            return;
        customSamplePath.clear();
        customSampleName.clear();
        patchIndex = juce::jlimit (0, (int) pack->patches.size() - 1, index);
        packRef = pack;
        i = patchIndex;
    }
    loading = true;
    applyDefaultsOnLoad = applyDefaults;
    loader.removeAllJobs (false, 0);
    loader.addJob ([this, packRef, i]
    {
        auto p = packRef->loadPatch (i, formats);
        std::shared_ptr<const Patch> oldPending;
        {
            const juce::SpinLock::ScopedLockType sl (swapLock);
            oldPending = std::move (pending);
            pending = std::move (p);
            hasPending.store (true, std::memory_order_release);
        }
        // oldPending freed outside swapLock
    });
    if (onPatchChanged) onPatchChanged();
}

void SojuProcessor::stepPatch (int delta)
{
    if (pack && ! pack->patches.empty())
        selectPatch ((patchIndex + delta + (int) pack->patches.size()) % (int) pack->patches.size());
}

void SojuProcessor::timerCallback()
{
    // free retired patch data off the audio thread and outside swapLock
    std::shared_ptr<const Patch> toFree;
    {
        const juce::SpinLock::ScopedLockType sl (swapLock);
        toFree = std::move (retired);
    }
    toFree.reset();

    if (notifyLoaded.exchange (false))
    {
        loading = false;
        if (applyDefaultsOnLoad.exchange (false))
        {
            std::shared_ptr<const Patch> p;
            {
                const juce::SpinLock::ScopedLockType sl (swapLock);
                p = active;
            }
            if (p)
            {
                auto set = [this] (const char* id, float v)
                {
                    if (auto* prm = params.getParameter (id))
                        prm->setValueNotifyingHost (prm->convertTo0to1 (v));
                };
                set ("tone", p->defaults.tone); set ("attack", p->defaults.attack); set ("release", p->defaults.release);
                set ("motion", p->defaults.motion); set ("echo", p->defaults.echo); set ("space", p->defaults.space);
            }
        }
        if (onPatchChanged) onPatchChanged();
    }
}

void SojuProcessor::prepareToPlay (double sampleRate, int block)
{
    sr = sampleRate > 1.0 ? sampleRate : 44100.0;
    const juce::uint32 blk = (juce::uint32) juce::jmax (1, block);
    juce::dsp::ProcessSpec spec { sr, blk, 2 };
    hp.prepare (spec); hp.setType (juce::dsp::StateVariableTPTFilterType::highpass); hp.setCutoffFrequency (25.0f);
    lp.prepare (spec); lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass); lp.setResonance (0.707f);
    lastFilterType = FilterType::LP;
    chorus.prepare (spec); chorus.setRate (0.32f); chorus.setDepth (0.28f); chorus.setCentreDelay (7.0f); chorus.setFeedback (0.0f);
    reverb.prepare (spec);
    lastSpaceParam = -1.0f;
    lastChorusMix = -1.0f;
    reverbTailSamples = 0;
    echoTailSamples = 0;

    delayBuf.setSize (2, (int) (sr * 2.5) + 1);
    delayBuf.clear();
    delayWrite = 0;
    fbState[0] = fbState[1] = 0;
    tiltState[0] = tiltState[1] = 0;
    driveCur = juce::jlimit (0.0f, 1.0f, pDrive->load() / 100.0f);
    crushHold[0] = crushHold[1] = 0;
    crushCounter = 0;
    bend = 0.0f;
    ccCutOct = 0.0f;
    ccResAdd = 0.0f;

    cutoff.reset (sr, 0.025); cutoff.setCurrentAndTargetValue (toneHz (*pTone));
    echoWet.reset (sr, 0.04); echoWet.setCurrentAndTargetValue (*pEcho / 100.0f * 0.45f);
    chorusMix.reset (sr, 0.04); chorusMix.setCurrentAndTargetValue (*pMotion / 100.0f * 0.7f);
    resSmooth.reset (sr, 0.025); resSmooth.setCurrentAndTargetValue (0.707f);
    pressSmooth.reset (sr, 0.02); pressSmooth.setCurrentAndTargetValue (0.0f);
    tiltSmooth.reset (sr, 0.025); tiltSmooth.setCurrentAndTargetValue (0.0f);
    driveSmooth.reset (sr, 0.02); driveSmooth.setCurrentAndTargetValue (driveCur);
    outputGain = 1.0f;
    outputHold = 0;
    outputHoldLength = juce::roundToInt (sr * 0.015);
    outputRecovery = (float) -std::expm1 (-1.0 / (0.15 * sr));
    volSmooth.reset (sr, 0.02); volSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pVolume->load()));
    ccCutSmooth.reset (sr, 0.02); ccCutSmooth.setCurrentAndTargetValue (0.0f);
    ccResSmooth.reset (sr, 0.02); ccResSmooth.setCurrentAndTargetValue (0.0f);
    curModP1 = 0.0f;

    const float initBeat = 60.0f / juce::jlimit (40.0f, 240.0f, hostBpm.load());
    const float initDl = (float) juce::jlimit (1, delayBuf.getNumSamples() - 2, (int) (initBeat * 0.75 * sr));
    const float initDr = (float) juce::jlimit (1, delayBuf.getNumSamples() - 2, (int) (initDl * 1.02f));
    delaySampsL.reset (sr, 0.08); delaySampsL.setCurrentAndTargetValue (initDl);
    delaySampsR.reset (sr, 0.08); delaySampsR.setCurrentAndTargetValue (initDr);

    cycEnv.prepare (sr);
    modLfo.prepare (sr);
    arp.prepare (sr);
    prevArpOn = pArpOn->load() > 0.5f;
    monoStackSize = 0;
    lastMonoNote = -1;
    sustainPedal = false;

    for (size_t i = 0; i < voices.size(); ++i)
    {
        auto& v = voices[i];
        v.env.setSampleRate (sr);
        v.zone = nullptr;
        v.rng = (uint32_t) (0x9e3779b9u + i * 2654435761u);
    }
}

Voice* SojuProcessor::pickVoice (int)
{
    for (auto& c : voices)
        if (! c.active())
            return &c;
    // Prefer already-fading (choked/stolen) voices first
    Voice* best = nullptr;
    for (auto& c : voices)
        if (c.stealStep > 0.0f && (best == nullptr || c.stealFade < best->stealFade))
            best = &c;
    if (best != nullptr) return best;
    // Next prefer voices already in release
    for (auto& c : voices)
        if (! c.held && ! c.sustained && (best == nullptr || c.age < best->age))
            best = &c;
    if (best != nullptr) return best;
    // Fallback: oldest held voice
    best = &voices[0];
    for (auto& c : voices)
        if (c.age < best->age)
            best = &c;
    return best;
}

int SojuProcessor::heldPhysicalNotes() const
{
    int count = 0;
    for (auto& v : voices)
        if (v.active() && v.held)
            ++count;
    return count;
}

void SojuProcessor::handleNoteOn (int note, int vel, int sampleOffset)
{
    if (vel <= 0) { handleNoteOff (note); return; }
    if (pArpOn->load() > 0.5f)
    {
        arp.noteOn (note, vel, pArpHold->load() > 0.5f);
        return;
    }
    const auto vmode = (VoiceMode) juce::jlimit (0, 3, (int) std::round (pVMode->load()));
    const bool wasHeld = monoStackSize > 0;
    if (vmode == VoiceMode::Mono)
    {
        // Push note onto mono stack
        int found = -1;
        for (int i = 0; i < monoStackSize; ++i) if (monoStack[(size_t) i] == note) found = i;
        if (found >= 0)
            for (int i = found; i < monoStackSize - 1; ++i) monoStack[(size_t) i] = monoStack[(size_t) (i + 1)];
        else if (monoStackSize < (int) monoStack.size())
            ++monoStackSize;
        monoStack[(size_t) (monoStackSize - 1)] = note;
        startVoice (note, vel, sampleOffset, wasHeld && pGlide->load() > 0.5f);
    }
    else
    {
        startVoice (note, vel, sampleOffset, false);
    }
}

void SojuProcessor::handleNoteOff (int note)
{
    if (pArpOn->load() > 0.5f)
    {
        arp.noteOff (note, pArpHold->load() > 0.5f);
        return;
    }
    const auto vmode = (VoiceMode) juce::jlimit (0, 3, (int) std::round (pVMode->load()));
    if (vmode == VoiceMode::Mono)
    {
        int found = -1;
        for (int i = 0; i < monoStackSize; ++i) if (monoStack[(size_t) i] == note) found = i;
        if (found >= 0)
        {
            for (int i = found; i < monoStackSize - 1; ++i) monoStack[(size_t) i] = monoStack[(size_t) (i + 1)];
            --monoStackSize;
        }
        if (monoStackSize > 0)
        {
            const int prevNote = monoStack[(size_t) (monoStackSize - 1)];
            for (auto& v : voices)
                if (v.active() && v.held)
                {
                    v.note = prevNote;
                    v.targetPitchNote = (double) prevNote;
                    lastMonoNote = prevNote;
                }
            return;
        }
    }
    stopNote (note);
}

void SojuProcessor::handleAllNotesOff (bool immediate)
{
    sustainPedal = false;
    monoStackSize = 0;
    cycEnv.release();
    std::array<ArpEvent, Arpeggiator::kMaxEvents> evs {};
    int evCount = 0;
    arp.allNotesOff (evs, evCount);
    const float fastFade = 1.0f / (float) juce::jmax (8.0, 0.005 * sr);
    for (auto& v : voices)
    {
        if (! v.active()) continue;
        v.held = false;
        v.sustained = false;
        v.env.noteOff();
        if (immediate) v.stealStep = fastFade;
    }
}

void SojuProcessor::startVoice (int note, int vel, int sampleOffset, bool legato)
{
    if (! active)
        return;
    const Zone* zs[8];
    const int nz = active->findZones (note, vel, zs);
    if (nz <= 0) return;

    const bool firstNote = heldPhysicalNotes() == 0;
    const auto vmode = (VoiceMode) juce::jlimit (0, 3, (int) std::round (pVMode->load()));
    const auto cycMode = (CycMode) juce::jlimit (0, 2, (int) std::round (pCMode->load()));
    const float vt = active->velocity;
    const float velNorm = juce::jlimit (0.0f, 1.0f, (float) vel / 127.0f);
    const float vg = (1.0f - vt) + vt * std::pow (velNorm, 1.6f);
    const float keyBi = ((float) note - 60.0f) / 60.0f;
    lastKeyVel = juce::jlimit (-1.0f, 1.0f, 0.5f * keyBi + 0.5f * (velNorm * 2.0f - 1.0f));

    if (firstNote || vmode != VoiceMode::Para)
        cycEnv.trigger (cycMode);

    // Choke pass BEFORE allocating new voices so multi-layer zones in the same group never choke each other.
    for (int k = 0; k < nz; ++k)
    {
        const int grp = zs[k]->group;
        if (grp > 0)
            for (auto& c : voices)
                if (c.active() && c.zone->group == grp && c.stealStep == 0.0f)
                    c.stealStep = 1.0f / (float) juce::jmax (8.0, 0.005 * sr);
    }

    // Mono mode glides/steals active held voices softly
    if (vmode == VoiceMode::Mono)
    {
        if (legato)
        {
            bool retargeted = false;
            for (auto& c : voices)
                if (c.active() && c.held && c.stealStep == 0.0f)
                {
                    c.note = note;
                    c.targetPitchNote = (double) note;
                    retargeted = true;
                }
            if (retargeted)
            {
                lastMonoNote = note;
                return;
            }
        }
        for (auto& c : voices)
            if (c.active() && c.stealStep == 0.0f)
                c.stealStep = 1.0f / (float) juce::jmax (8.0, 0.004 * sr);
    }

    const bool useUnison = (vmode == VoiceMode::Unison);
    const int copies = useUnison ? 3 : 1;
    static constexpr float kUniDetune[3] = { -0.14f, 0.0f, 0.14f };
    static constexpr float kUniPan[3]    = { -0.65f, 0.0f, 0.65f };
    const float uniGain = useUnison ? 0.62f : 1.0f;

    for (int k = 0; k < nz; ++k)
    {
        const Zone* z = zs[k];
        for (int u = 0; u < copies; ++u)
        {
            Voice* v = pickVoice();
            const bool stolen = v->active();
            const double startPitch = (lastMonoNote >= 0 && (vmode == VoiceMode::Mono || pGlide->load() > 0.5f))
                ? (double) lastMonoNote : (double) note;

            v->zone = z;
            v->note = note;
            v->curPitchNote = startPitch;
            v->targetPitchNote = (double) note;
            v->detuneSemitones = useUnison ? kUniDetune[u] : 0.0f;
            v->xpose = active->mapShift[note & 127];
            const bool looped = z->loopEnd > z->loopStart && z->loopStart >= 0;
            const auto engMode = (EngineMode) juce::jlimit (0, 4, (int) std::round (pEngine->load()));
            const auto dirMode = (PlayDir) juce::jlimit (0, 2, (int) std::round (pPlayDir->load()));
            const int zlen = z->data.getNumSamples();
            int startFrame = 0;
            if (dirMode == PlayDir::Reverse)
            {
                startFrame = juce::jmax (0, (looped ? z->loopEnd : (zlen - 2)));
                v->playDir = -1;
            }
            else
            {
                if (engMode == EngineMode::Classic && curModP1 > 0.002f)
                {
                    const int maxStart = juce::jmax (0, looped ? z->loopStart : (zlen - 17));
                    startFrame = juce::jlimit (0, maxStart, (int) (curModP1 * 0.75f * (float) maxStart));
                }
                v->playDir = 1;
            }
            v->pingToggle = 0;
            v->filter.reset();
            v->pos = (double) startFrame;
            v->vt = (double) startFrame;
            v->vtEnded = false;
            v->gain = vg * z->gain * active->gain * uniGain;
            const float totalPan = juce::jlimit (-1.0f, 1.0f, z->pan + (useUnison ? kUniPan[u] : 0.0f));
            v->panL = totalPan > 0 ? 1.0f - totalPan : 1.0f;
            v->panR = totalPan < 0 ? 1.0f + totalPan : 1.0f;
            v->lastVelNorm = velNorm;
            v->keyVelBi = lastKeyVel;
            v->lastEnv = 0.0f;
            v->useStretch = false;
            v->stretching = false;
            v->unity = false;
            v->ginit = false;
            v->gdie = false;
            v->dgLast = 1.0f;
            v->prevG = 1.0f;
            v->lastGrainPos = (double) startFrame;
            v->held = true;
            v->sustained = false;
            v->age = ++ageCounter;
            v->stealFade = 1.0f;
            v->stealStep = 0.0f;
            v->slice = -1;
            v->xf = 0;
            v->gate = 1;
            for (int g = 0; g < Voice::kMaxGrains; ++g)
            {
                v->gon[g] = false;
                v->gage[g] = 0;
                v->glim[g] = 1e300;
            }
            v->gcount = 0;
            v->gnext = 0;
            v->tail = false;
            v->tfade = 0;
            v->sampleLoopInit = false;
            v->scanPos = 0.0;

            const double loopSec = looped ? (z->loopEnd - z->loopStart + 1) / z->sampleRate : 0.0;
            const double up = (double) (note - z->root) + z->tune;
            juce::ignoreUnused (sampleOffset);
            v->keep = ! z->fixed && looped && loopSec >= 0.15 && up > 9.0 && ! (z->bpm > 0 && z->beats > 0);
            if (v->keep)
            {
                const int G = juce::jmax (256, (int) (0.08 * sr)), H = G / 2;
                const int stagger = (int) ((v->age * 97) % (uint64_t) juce::jmax (1, H / 2));
                v->gpos[0] = v->gpos[1] = (double) startFrame;
                v->gage[0] = H;
                v->gage[1] = 0;
                v->gon[0] = v->gon[1] = true;
                v->gcount = H - stagger;
                v->gnext = 0;
                v->ginit = true;
            }

            juce::ADSR::Parameters ap;
            ap.attack = juce::jmax ((stolen || startFrame > 0) ? 0.002f : 0.0f, attackSec (*pAttack));
            ap.decay = decaySec (*pDecay);
            ap.sustain = juce::jlimit (0.0f, 1.0f, *pSustain / 100.0f);
            ap.release = releaseSec (*pRelease);
            v->env.setParameters (ap);
            v->env.reset();
            v->env.noteOn();
        }
    }
    lastMonoNote = note;
}

void SojuProcessor::stopNote (int note)
{
    const bool oneshot = active != nullptr && active->oneshot;
    for (auto& v : voices)
        if (v.active() && v.note == note && v.held)
        {
            // one-shot patches let hits ring out; a zone that loops would never end, so it releases normally
            const bool loops = v.zone->loopEnd > v.zone->loopStart && v.zone->loopStart >= 0;
            if (oneshot && ! loops) { v.held = false; continue; }
            v.held = false;
            if (sustainPedal) v.sustained = true;
            else v.env.noteOff();
        }
    if (heldPhysicalNotes() == 0 && ! sustainPedal)
        cycEnv.release();
}

static inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
{
    const float c = (x1 - xm1) * 0.5f;
    const float v = x0 - x1;
    const float w = c + v;
    const float a = w + v + (x2 - x0) * 0.5f;
    const float b = w + a;
    return ((((a * t) - b) * t + c) * t + x0);
}

static inline void readZoneHermite (const float* c0, const float* c1, int len, bool loop, int ls, int ll, int le,
                                    double p, float& l, float& r) noexcept
{
    auto at = [&] (const float* d, int i) noexcept -> float
    {
        if (i < 0) return 0.0f;
        if (loop && i > le && ll > 0) i = ls + (i - ls) % ll;
        return i < len ? d[i] : 0.0f;
    };
    const int i = (int) p;
    const float t = (float) (p - i);
    if (i >= 1 && i + 2 < len && ! (loop && i + 2 > le))
    {
        l = hermite (c0[i - 1], c0[i], c0[i + 1], c0[i + 2], t);
        r = hermite (c1[i - 1], c1[i], c1[i + 1], c1[i + 2], t);
    }
    else
    {
        l = hermite (at (c0, i - 1), at (c0, i), at (c0, i + 1), at (c0, i + 2), t);
        r = hermite (at (c1, i - 1), at (c1, i), at (c1, i + 1), at (c1, i + 2), t);
    }
}

void SojuProcessor::renderClassicVoice (Voice& v, float* L, float* R, int num, bool sync, float host,
                                        float decS, float susL, float relS, float fineSemi, double glideCoeff,
                                        const VoiceRenderCtx& ctx)
{
    const Zone& z = *v.zone;
    const int len = z.data.getNumSamples();
    if (len <= 0) { v.zone = nullptr; return; }
    const bool loop = z.loopEnd > z.loopStart && z.loopStart >= 0 && z.loopEnd < len;
    const int ls = z.loopStart, le = z.loopEnd, ll = le - ls + 1;
    const float* c0 = z.data.getReadPointer (0);
    const float* c1 = z.data.getReadPointer (z.data.getNumChannels() > 1 ? 1 : 0);

    if (glideCoeff > 0.0)
        v.curPitchNote += (v.targetPitchNote - v.curPitchNote) * (1.0 - std::pow (glideCoeff, num));
    else
        v.curPitchNote = v.targetPitchNote;

    const float dKV = v.keyVelBi - ctx.lastKeyVel;
    const float voiceModPitchSemi = ctx.modPitchSemi + ((v.lastEnv - ctx.envPeak) * ctx.mat[1][0] + dKV * ctx.mat[4][0]) * 24.0f;
    static constexpr float kBendRange[3] = { 2.0f, 7.0f, 12.0f };
    const float bendSemi = bend * kBendRange[juce::jlimit (0, 2, (int) std::round (pBend->load()))];
    const double pitchSemi = (z.fixed ? 0.0 : (v.curPitchNote - z.root)) + v.xpose + z.tune + fineSemi + bendSemi + v.detuneSemitones + voiceModPitchSemi + ctx.octaveSemi;
    v.inc = std::pow (2.0, pitchSemi / 12.0) * z.sampleRate / sr;

    {
        auto p = v.env.getParameters();
        if (std::abs (p.decay - decS) > 1e-5f || std::abs (p.sustain - susL) > 1e-4f || std::abs (p.release - relS) > 1e-5f)
        {
            p.decay = decS; p.sustain = susL; p.release = relS;
            v.env.setParameters (p);
        }
    }

    auto at = [&] (const float* d, int i) noexcept -> float
    {
        if (i < 0) return 0.0f;
        if (loop && i > le && ll > 0) i = ls + (i - ls) % ll;
        return i < len ? d[i] : 0.0f;
    };

    const float keyTrkOct = ctx.keyTrack01 * (float) (v.curPitchNote - 60.0) / 12.0f;
    const float voiceResBase = ctx.resBase01 + ctx.resModSum + dKV * ctx.mat[4][5];
    auto updateVoiceFilter = [&] (float envVal) noexcept
    {
        const float dEnv = envVal - ctx.envPeak;
        const float voiceCutOct = ctx.modCutOct + (dEnv * ctx.mat[1][4] + dKV * ctx.mat[4][4]) * 5.0f + keyTrkOct;
        const float vc = juce::jlimit (20.0f, (float) (sr * 0.45), ctx.baseCut * std::pow (2.0f, ctx.fenvAmt * envVal * 4.5f + voiceCutOct));
        const float rN = juce::jlimit (0.0f, 1.0f, voiceResBase + dEnv * ctx.mat[1][5]);
        const float vq = 0.707f + rN * rN * 8.3f;
        v.filter.setParams (sr, vc, vq);
    };

    const bool synced = sync && z.bpm > 0 && z.beats > 0 && host > 20.0f;
    bool stretch = (synced || v.keep) && ctx.playDirMode == PlayDir::Forward;
    const double tempoInc = synced ? (double) host / z.bpm * z.sampleRate / sr : z.sampleRate / sr;

    // Host tempo within 0.2% of the recording: play it straight at the host's rate (under 4 cents of
    // pitch) so an unstretched loop is bit-for-bit the unsynced loop. Once the stretcher has run for a
    // note it keeps running, so the play position never jumps mid-note.
    bool unity = false;
    if (stretch && synced && ! v.keep && ! v.stretching)
    {
        const double q = tempoInc / juce::jmax (1e-9, v.inc);
        if (std::abs (q - 1.0) < (v.unity ? 0.004 : 0.002)) { unity = true; v.inc *= q; }
    }
    if (stretch && ! unity && v.unity)
    {
        v.vt = v.pos;          // leaving straight playback: the stretcher picks up where it is
        v.slice = -2;
        v.ginit = false;
    }
    v.unity = unity;
    if (unity) stretch = false;
    v.useStretch = stretch;
    if (stretch) v.stretching = true;
    if (! stretch)
    {
        for (int s = 0; s < num; ++s)
        {
            const float envVal = v.env.getNextSample();
            v.lastEnv = envVal;
            if (ctx.polyFilt && (s & 15) == 0) updateVoiceFilter (envVal);
            const float e = envVal * v.gain * v.stealFade;
            float l, r;
            readZoneHermite (c0, c1, len, loop, ls, ll, le, v.pos, l, r);
            if (ctx.polyFilt) v.filter.process (l, r, ctx.ftype);
            L[s] += l * e * v.panL;
            R[s] += r * e * v.panR;
            const int dirSign = (ctx.playDirMode == PlayDir::Reverse) ? -1 : v.playDir;
            v.pos += v.inc * (double) dirSign;
            if (v.stealStep > 0.0f)
            {
                v.stealFade -= v.stealStep;
                if (v.stealFade <= 0.0f) { v.zone = nullptr; break; }
            }
            if (loop)
            {
                if (ctx.playDirMode == PlayDir::PingPong)
                {
                    if (v.pos >= (double) le)      { v.pos = (double) le; v.playDir = -1; }
                    else if (v.pos <= (double) ls) { v.pos = (double) ls; v.playDir = 1; }
                }
                else if (ctx.playDirMode == PlayDir::Reverse)
                {
                    while (v.pos < (double) ls) v.pos += ll;
                }
                else
                {
                    while (v.pos > le + 1) v.pos -= ll;
                }
            }
            else if (ctx.playDirMode == PlayDir::Reverse)
            {
                if (v.pos < 0.0) { v.zone = nullptr; break; }
            }
            else if (ctx.playDirMode == PlayDir::PingPong)
            {
                if (v.pos >= len - 1) { v.pos = (double) (len - 1); v.playDir = -1; }
                else if (v.pos <= 0.0) { v.pos = 0.0; v.playDir = 1; }
            }
            else if (v.pos >= len) { v.zone = nullptr; break; }
            if (! v.env.isActive()) { v.zone = nullptr; break; }
        }
        return;
    }

    // ---- tempo-synced playback ----
    // v.vt walks the recording's own timeline at the host's rate. Sliced zones replay each hit at its
    // natural speed from the moment v.vt reaches it; unsliced zones are read as overlapping grains.
    const double end = loop ? (double) le + 1 : (double) len;
    const double wrapTo = loop ? (double) ls : -1.0;
    const int ns = synced ? (int) z.slices.size() : 0;
    const int xfN = juce::jmax (16, (int) (0.003 * sr));
    const float fadeInMul = (float) xfN / (float) juce::jmax (4, (int) (0.0007 * sr));
    const int G = juce::jmax (256, (int) ((synced ? 0.06 : 0.08) * sr)), H = G / 2;
    const double fadeSrc = 0.004 * z.sampleRate;
    const int HS = juce::jmax (128, (int) (0.025 * sr));

    // Where a new grain should start so it lines up with the grain already sounding: the best match of
    // the two waveforms (both channels) within +-10 ms of the wanted position, over a 12 ms window.
    auto align = [&] (double target, int other) noexcept -> double
    {
        if (! v.gon[other]) return target;
        const double pOld = v.gpos[other];
        const int D = juce::jmax (8, (int) (0.010 * z.sampleRate));
        constexpr int W = 128;
        const double step = juce::jmax (1.0, v.inc) * juce::jmax (1.0, 0.012 * z.sampleRate / W);
        auto mono = [&] (double p) noexcept { const int i = (int) p; return at (c0, i) + at (c1, i); };
        float ref[W];
        double rr = 0;
        for (int j = 0; j < W; ++j)
        {
            ref[j] = mono (pOld + j * step);
            rr += ref[j] * ref[j];
        }
        if (rr <= 1e-9) return target;
        auto score = [&] (int d) noexcept -> double
        {
            const double p0 = target + d;
            if (p0 < 0) return -2.0;
            double xy = 0, yy = 0;
            for (int j = 0; j < W; ++j)
            {
                const float y = mono (p0 + j * step);
                xy += ref[j] * y;
                yy += y * y;
            }
            return (yy > 1e-12) ? (xy * xy / (rr * yy)) * (xy >= 0.0 ? 1.0 : -1.0) : 0.0;
        };
        double best = -2.0;
        int bestD = 0;
        for (int d = -D; d <= D; d += 2)
        {
            // prefer the wanted position unless another is clearly better: keeps timing tight
            const double c = score (d) - 0.02 * std::abs ((double) d) / D;
            if (c > best) { best = c; bestD = d; }
        }
        const int cd = bestD;
        for (int d = cd - 1; d <= cd + 1; d += 2)
        {
            const double c = score (d) - 0.02 * std::abs ((double) d) / D;
            if (c > best) { best = c; bestD = d; }
        }
        return juce::jmax (0.0, target + bestD);
    };

    for (int s = 0; s < num; ++s)
    {
        const float envVal = v.env.getNextSample();
        v.lastEnv = envVal;
        if (ctx.polyFilt && (s & 15) == 0) updateVoiceFilter (envVal);
        const float e = envVal * v.gain * v.stealFade;
        float l = 0, r = 0;

        if (ns > 0)
        {
            if (! v.vtEnded)
            {
                int k = (v.slice >= 0 && v.slice < ns && z.slices[(size_t) v.slice] <= v.vt) ? v.slice : -1;
                while (k + 1 < ns && z.slices[(size_t) k + 1] <= v.vt) ++k;
                if (k < 0) k = 0;
                if (k != v.slice)
                {
                    // -1: note start, -2: joined from straight playback. Both are already in place.
                    const bool inPlace = v.slice == -1 || v.slice == -2;
                    bool anyGrain = false;
                    for (int g = 0; g < 2; ++g) anyGrain = anyGrain || v.gon[g];
                    // the read head arrived at the new slice by itself (tempo ratio of 1): nothing to do
                    const bool continuous = ! v.tail && ! anyGrain && std::abs (v.pos - v.vt) <= 2.0;
                    if (! inPlace && ! continuous)
                    {
                        // hand over: whatever is sounding fades out over xfN while the new slice fades in
                        v.prevPos = v.pos;
                        v.prevG = v.dgLast;
                        v.xf = 1.0f;
                        v.gdie = anyGrain;
                        v.pos = v.vt;
                    }
                    v.slice = k;
                    v.tail = false; v.tfade = 0;
                }
                const double sStart = (double) z.slices[(size_t) k];
                const double nextStart = k + 1 < ns ? (double) z.slices[(size_t) k + 1] : end;
                const double Lk = nextStart - sStart;
                const double q = tempoInc / juce::jmax (1e-4, v.inc);
                // Slower than recorded: the hit plays through untouched for as long as possible, then its
                // tail is stretched (by at most 2x) to reach the next hit. Grains start early enough to
                // finish inside the slice, so nothing is cut off at the boundary.
                const bool hybrid = q < 0.999;
                const double Gs = 2.0 * HS * v.inc;
                const double Tw = juce::jmin (0.045 * z.sampleRate, 0.5 * Lk);
                const double Td = juce::jmax (Tw, juce::jmin (Lk * (2.0 - 1.0 / juce::jmax (0.05, q)), Lk - 2.0 * Gs));
                const double Le = juce::jmax (Td, Lk - Gs);
                float dg = 1.0f;
                if (hybrid && ! v.tail && v.pos - sStart >= Td)
                {
                    v.tail = true; v.tfade = 0; v.gcount = 0;
                    if (v.gdie) { v.gdie = false; v.gon[0] = v.gon[1] = false; }
                }
                if (hybrid && v.tail)
                {
                    dg = v.tfade < HS ? 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) v.tfade / (float) HS) : 0.0f;
                    ++v.tfade;
                }
                if (dg > 0.0f)
                {
                    readZoneHermite (c0, c1, len, loop, ls, ll, le, v.pos, l, r);
                    if (hybrid && v.pos > nextStart - fadeSrc) dg *= (float) juce::jmax (0.0, (nextStart - v.pos) / fadeSrc);
                    l *= dg; r *= dg;
                    v.pos += v.inc;
                }
                v.dgLast = dg;
                if (hybrid && v.tail)
                {
                    if (v.gcount <= 0)
                    {
                        const double u = v.vt - sStart;
                        double src = Td + (u - Td * q) * (Le - Td) / juce::jmax (1.0, Lk - Td * q);
                        src = juce::jlimit (Td, Le, src);
                        double startAt = v.tfade <= 1 ? v.pos : align (sStart + src, v.gnext ^ 1);
                        if (v.tfade > 1 && nextStart - Gs >= sStart + Td) startAt = juce::jmin (startAt, nextStart - Gs);
                        v.gpos[v.gnext] = startAt; v.gage[v.gnext] = 0; v.gon[v.gnext] = true; v.glim[v.gnext] = nextStart;
                        v.gnext ^= 1; v.gcount = HS;
                    }
                    --v.gcount;
                }
            }
            const float xfNow = juce::jmax (0.0f, v.xf);
            if (xfNow > 0.0f)
            {
                // the incoming hit is up within 0.7 ms so its attack stays sharp; the outgoing sound takes 3 ms to go
                const float in = juce::jmin (1.0f, (1.0f - xfNow) * fadeInMul);
                l *= in; r *= in;
                if (v.prevG > 0.0f)
                {
                    float pl, pr;
                    readZoneHermite (c0, c1, len, loop, ls, ll, le, v.prevPos, pl, pr);
                    l += pl * xfNow * v.prevG;
                    r += pr * xfNow * v.prevG;
                    v.prevPos += v.inc;
                }
            }
            bool anyGrain = false;
            const float gk = v.gdie ? xfNow : 1.0f;
            for (int g = 0; g < 2; ++g)
            {
                if (! v.gon[g]) continue;
                anyGrain = true;
                const float w = hannLut ((float) v.gage[g] / (float) (2 * HS)) * gk;
                const float lim = (float) juce::jlimit (0.0, 1.0, (v.glim[g] - v.gpos[g]) / fadeSrc);
                float gl, gr;
                readZoneHermite (c0, c1, len, loop, ls, ll, le, v.gpos[g], gl, gr);
                l += gl * w * lim; r += gr * w * lim;
                v.gpos[g] += v.inc;
                if (++v.gage[g] >= 2 * HS || lim <= 0.0f) v.gon[g] = false;
            }
            if (v.xf > 0.0f)
            {
                v.xf -= 1.0f / (float) xfN;
                if (v.xf <= 0.0f && v.gdie) { v.gdie = false; v.gon[0] = v.gon[1] = false; }
            }
            if (v.vtEnded && ! anyGrain && v.xf <= 0.0f)
            {
                v.zone = nullptr;
                break;
            }
        }
        else
        {
            if (! v.ginit)
            {
                // open with a pair of grains that already add up to full level, so the attack is intact
                v.ginit = true;
                v.gpos[0] = v.gpos[1] = v.vt;
                v.gage[0] = H; v.gage[1] = 0;
                v.gon[0] = v.gon[1] = true;
                v.gcount = H; v.gnext = 0;
            }
            if (! v.vtEnded)
            {
                if (v.gcount <= 0)
                {
                    const double st = align (v.vt, v.gnext ^ 1);
                    v.gpos[v.gnext] = st; v.gage[v.gnext] = 0; v.gon[v.gnext] = true;
                    v.gnext ^= 1; v.gcount = H;
                }
                --v.gcount;
            }
            bool anyGrain = false;
            for (int g = 0; g < 2; ++g)
            {
                if (! v.gon[g]) continue;
                anyGrain = true;
                const float w = hannLut ((float) v.gage[g] / (float) G);
                float gl, gr;
                double gp = v.gpos[g];
                if (wrapTo >= 0) { while (gp >= end) gp -= end - wrapTo; }
                readZoneHermite (c0, c1, len, loop, ls, ll, le, gp, gl, gr);
                l += gl * w; r += gr * w;
                v.gpos[g] += v.inc;
                if (++v.gage[g] >= G) v.gon[g] = false;
            }
            if (v.vtEnded && ! anyGrain)
            {
                v.zone = nullptr;
                break;
            }
        }

        if (ctx.polyFilt) v.filter.process (l, r, ctx.ftype);
        L[s] += l * e * v.panL;
        R[s] += r * e * v.panR;
        if (! v.vtEnded)
        {
            v.vt += tempoInc;
            if (v.vt >= end)
            {
                if (wrapTo >= 0) v.vt = wrapTo + std::fmod (v.vt - end, end - wrapTo);
                else v.vtEnded = true; // let active slice/grain tails ring out smoothly
            }
        }
        if (v.stealStep > 0.0f)
        {
            v.stealFade -= v.stealStep;
            if (v.stealFade <= 0.0f) { v.zone = nullptr; break; }
        }
        if (! v.env.isActive()) { v.zone = nullptr; break; }
    }
}

void SojuProcessor::renderSampleVoice (Voice& v, float* L, float* R, int num,
                                       float decS, float susL, float relS, double glideCoeff,
                                       const VoiceRenderCtx& ctx)
{
    const Zone& z = *v.zone;
    const int len = z.data.getNumSamples();
    if (len <= 16) { v.zone = nullptr; return; }
    v.useStretch = false;
    const float* c0 = z.data.getReadPointer (0);
    const float* c1 = z.data.getReadPointer (z.data.getNumChannels() > 1 ? 1 : 0);

    const int startFrame = juce::jlimit (0, len - 17, (int) (ctx.modP1 * (float) (len - 17)));
    const int winLen = juce::jmax (16, (int) (juce::jlimit (0.01f, 1.0f, ctx.modP2) * (float) (len - startFrame)));
    const int endFrame = juce::jmin (len - 1, startFrame + winLen - 1);
    const bool doLoop = ctx.modP3 > 0.5f;
    const float edgeAmt = doLoop ? (ctx.modP3 - 0.5f) * 2.0f : (0.5f - ctx.modP3) * 2.0f;
    const int fadeLen = juce::jlimit (16, juce::jmax (16, winLen / 3), (int) (edgeAmt * (float) winLen * 0.25f) + 32);

    const bool reverse = ctx.playDirMode == PlayDir::Reverse;
    const bool wrapLoop = doLoop && ctx.playDirMode != PlayDir::PingPong;
    const int overlap = juce::jmin (fadeLen, (endFrame - startFrame) / 3);
    const double period = (double) (endFrame - startFrame - overlap);

    if (! v.sampleLoopInit)
    {
        v.pos = (ctx.playDirMode == PlayDir::Reverse) ? (double) endFrame : (double) startFrame;
        v.playDir = (ctx.playDirMode == PlayDir::Reverse) ? -1 : 1;
        v.sampleLoopInit = true;
    }

    if (glideCoeff > 0.0)
        v.curPitchNote += (v.targetPitchNote - v.curPitchNote) * (1.0 - std::pow (glideCoeff, num));
    else
        v.curPitchNote = v.targetPitchNote;

    const float dKV = v.keyVelBi - ctx.lastKeyVel;
    const float voiceModPitchSemi = ctx.modPitchSemi + ((v.lastEnv - ctx.envPeak) * ctx.mat[1][0] + dKV * ctx.mat[4][0]) * 24.0f;
    static constexpr float kBendRange[3] = { 2.0f, 7.0f, 12.0f };
    const float bendSemi = bend * kBendRange[juce::jlimit (0, 2, (int) std::round (pBend->load()))];
    const double pitchSemi = (z.fixed ? 0.0 : (v.curPitchNote - z.root)) + v.xpose + z.tune + bendSemi + v.detuneSemitones + voiceModPitchSemi + ctx.octaveSemi;
    v.inc = std::pow (2.0, pitchSemi / 12.0) * z.sampleRate / sr;

    {
        auto p = v.env.getParameters();
        if (std::abs (p.decay - decS) > 1e-5f || std::abs (p.sustain - susL) > 1e-4f || std::abs (p.release - relS) > 1e-5f)
        {
            p.decay = decS; p.sustain = susL; p.release = relS;
            v.env.setParameters (p);
        }
    }

    const float keyTrkOct = ctx.keyTrack01 * (float) (v.curPitchNote - 60.0) / 12.0f;
    const float voiceResBase = ctx.resBase01 + ctx.resModSum + dKV * ctx.mat[4][5];
    auto updateVoiceFilter = [&] (float envVal) noexcept
    {
        const float dEnv = envVal - ctx.envPeak;
        const float voiceCutOct = ctx.modCutOct + (dEnv * ctx.mat[1][4] + dKV * ctx.mat[4][4]) * 5.0f + keyTrkOct;
        const float vc = juce::jlimit (20.0f, (float) (sr * 0.45), ctx.baseCut * std::pow (2.0f, ctx.fenvAmt * envVal * 4.5f + voiceCutOct));
        const float rN = juce::jlimit (0.0f, 1.0f, voiceResBase + dEnv * ctx.mat[1][5]);
        const float vq = 0.707f + rN * rN * 8.3f;
        v.filter.setParams (sr, vc, vq);
    };

    for (int s = 0; s < num; ++s)
    {
        if (v.pos < startFrame) v.pos = (double) startFrame;
        if (v.pos > endFrame)   v.pos = (double) endFrame;
        const float envVal = v.env.getNextSample();
        v.lastEnv = envVal;
        if (ctx.polyFilt && (s & 15) == 0) updateVoiceFilter (envVal);
        const float e = envVal * v.gain * v.stealFade;

        float l, r;
        readZoneHermite (c0, c1, len, false, 0, len, len - 1, v.pos, l, r);

        const double distEnd = (double) endFrame - v.pos;
        const double distStart = v.pos - (double) startFrame;
        if (wrapLoop)
        {
            const double remaining = reverse ? distStart : distEnd;
            if (remaining < overlap)
            {
                // Blend into the next pass at its actual playback position.
                // Both stereo channels share the same equal-power envelope.
                const double nextPos = v.pos + (reverse ? period : -period);
                float wl, wr;
                readZoneHermite (c0, c1, len, false, 0, len, len - 1, nextPos, wl, wr);
                const float t = (float) (1.0 - remaining / overlap);
                const float phase = juce::MathConstants<float>::halfPi * t * t * (3.0f - 2.0f * t);
                const float out = std::cos (phase), in = std::sin (phase);
                l = l * out + wl * in;
                r = r * out + wr * in;
            }
        }
        else
        {
            const float winGain = (float) (juce::jmin (1.0, distStart / fadeLen)
                                         * juce::jmin (1.0, distEnd / fadeLen));
            l *= winGain;
            r *= winGain;
        }

        if (ctx.polyFilt) v.filter.process (l, r, ctx.ftype);
        L[s] += l * e * v.panL;
        R[s] += r * e * v.panR;
        const int dirSign = reverse ? -1 : (ctx.playDirMode == PlayDir::PingPong ? v.playDir : 1);
        v.pos += v.inc * (double) dirSign;

        if (ctx.playDirMode == PlayDir::PingPong)
        {
            if (v.pos >= (double) endFrame)        { v.pos = (double) endFrame; v.playDir = -1; }
            else if (v.pos <= (double) startFrame) { v.pos = (double) startFrame; v.playDir = 1; }
        }
        else if (doLoop)
        {
            // Skip the head already heard in the overlap and retain fractional
            // overshoot, even when one high-pitched step spans several periods.
            if (reverse && v.pos <= startFrame)
                v.pos = endFrame - overlap - std::fmod (startFrame - v.pos, period);
            else if (! reverse && v.pos >= endFrame)
                v.pos = startFrame + overlap + std::fmod (v.pos - endFrame, period);
        }
        else if ((ctx.playDirMode == PlayDir::Reverse && v.pos <= (double) startFrame)
                 || (ctx.playDirMode == PlayDir::Forward && v.pos >= (double) endFrame))
        {
            v.zone = nullptr;
            break;
        }
        if (v.stealStep > 0.0f)
        {
            v.stealFade -= v.stealStep;
            if (v.stealFade <= 0.0f) { v.zone = nullptr; break; }
        }
        if (! v.env.isActive()) { v.zone = nullptr; break; }
    }
}

void SojuProcessor::renderGranularVoice (Voice& v, float* L, float* R, int num,
                                         float decS, float susL, float relS, double glideCoeff, float bpm,
                                         const VoiceRenderCtx& ctx)
{
    const Zone& z = *v.zone;
    const int len = z.data.getNumSamples();
    if (len <= 16) { v.zone = nullptr; return; }
    v.useStretch = false;
    const float* c0 = z.data.getReadPointer (0);
    const float* c1 = z.data.getReadPointer (z.data.getNumChannels() > 1 ? 1 : 0);

    if (glideCoeff > 0.0)
        v.curPitchNote += (v.targetPitchNote - v.curPitchNote) * (1.0 - std::pow (glideCoeff, num));
    else
        v.curPitchNote = v.targetPitchNote;

    const float dKV = v.keyVelBi - ctx.lastKeyVel;
    const float voiceModPitchSemi = ctx.modPitchSemi + ((v.lastEnv - ctx.envPeak) * ctx.mat[1][0] + dKV * ctx.mat[4][0]) * 24.0f;
    static constexpr float kBendRange[3] = { 2.0f, 7.0f, 12.0f };
    const float bendSemi = bend * kBendRange[juce::jlimit (0, 2, (int) std::round (pBend->load()))];
    const double pitchSemi = (z.fixed ? 0.0 : (v.curPitchNote - z.root)) + v.xpose + z.tune + bendSemi + v.detuneSemitones + voiceModPitchSemi + ctx.octaveSemi;
    v.inc = std::pow (2.0, pitchSemi / 12.0) * z.sampleRate / sr;

    {
        auto p = v.env.getParameters();
        if (std::abs (p.decay - decS) > 1e-5f || std::abs (p.sustain - susL) > 1e-4f || std::abs (p.release - relS) > 1e-5f)
        {
            p.decay = decS; p.sustain = susL; p.release = relS;
            v.env.setParameters (p);
        }
    }

    int grainLen = 2048;
    int interval = 512;
    float normGain = 0.65f;

    if (ctx.engine == EngineMode::ScanGrains)
    {
        grainLen = juce::jmax (256, (int) ((0.015f + ctx.modP2 * 0.235f) * (float) sr));
        interval = juce::jmax (64, grainLen / 3);
        normGain = 0.7f;
    }
    else if (ctx.engine == EngineMode::CloudGrains)
    {
        grainLen = juce::jmax (384, (int) ((0.06f + ctx.modP3 * 0.28f) * (float) sr));
        const float density = 1.0f + ctx.modP2 * 3.0f; // 1..4 overlapping grains
        interval = juce::jmax (64, (int) ((float) grainLen / density));
        normGain = 0.55f;
    }
    else // HitGrains
    {
        const double hz = 2.0 + ctx.modP2 * 22.0 * (bpm / 120.0);
        interval = juce::jmax (64, (int) (sr / juce::jlimit (1.5, 40.0, hz)));
        grainLen = juce::jmax (128, (int) ((float) interval * (0.35f + ctx.modP3 * 0.9f)));
        normGain = 0.9f;
    }

    const float keyTrkOct = ctx.keyTrack01 * (float) (v.curPitchNote - 60.0) / 12.0f;
    const float voiceResBase = ctx.resBase01 + ctx.resModSum + dKV * ctx.mat[4][5];
    auto updateVoiceFilter = [&] (float envVal) noexcept
    {
        const float dEnv = envVal - ctx.envPeak;
        const float voiceCutOct = ctx.modCutOct + (dEnv * ctx.mat[1][4] + dKV * ctx.mat[4][4]) * 5.0f + keyTrkOct;
        const float vc = juce::jlimit (20.0f, (float) (sr * 0.45), ctx.baseCut * std::pow (2.0f, ctx.fenvAmt * envVal * 4.5f + voiceCutOct));
        const float rN = juce::jlimit (0.0f, 1.0f, voiceResBase + dEnv * ctx.mat[1][5]);
        const float vq = 0.707f + rN * rN * 8.3f;
        v.filter.setParams (sr, vc, vq);
    };

    const double basePos = (double) juce::jlimit (0, len - 1, (int) (ctx.modP1 * (float) (len - 1)));
    const double scanRate = ctx.engine == EngineMode::ScanGrains ? (ctx.modP3 * 1.5 * z.sampleRate / sr) : 0.0;

    for (int s = 0; s < num; ++s)
    {
        if (ctx.engine == EngineMode::ScanGrains)
        {
            v.scanPos += scanRate;
            if (basePos + v.scanPos >= len) v.scanPos = 0.0;
        }

        if (v.gcount <= 0)
        {
            int slot = -1;
            for (int g = 0; g < Voice::kMaxGrains; ++g)
                if (! v.gon[g]) { slot = g; break; }
            if (slot < 0) slot = v.gnext;
            v.gnext = (slot + 1) % Voice::kMaxGrains;

            double gp = basePos;
            float pan = 0.0f;
            float pmul = 1.0f;
            if (ctx.engine == EngineMode::ScanGrains)
            {
                const double jitter = (rand01 (v.rng) * 2.0 - 1.0) * ctx.modP3 * 0.08 * len;
                gp = std::fmod (basePos + v.scanPos + jitter + len, (double) len);
            }
            else if (ctx.engine == EngineMode::CloudGrains)
            {
                const double spread = (0.01 + ctx.modP3 * 0.25) * len;
                gp = juce::jlimit (0.0, (double) (len - 1), basePos + (rand01 (v.rng) * 2.0 - 1.0) * spread);
                pan = (rand01 (v.rng) * 2.0f - 1.0f) * ctx.modP3 * 0.85f;
                pmul = 1.0f + (rand01 (v.rng) * 2.0f - 1.0f) * ctx.modP3 * 0.025f;
            }
            else // HitGrains
            {
                const double jitter = (rand01 (v.rng) * 2.0 - 1.0) * ctx.modP3 * 0.06 * len;
                gp = juce::jlimit (0.0, (double) (len - 1), basePos + jitter);
                pan = (rand01 (v.rng) * 2.0f - 1.0f) * ctx.modP3 * 0.45f;
            }

            v.gpos[slot] = gp;
            v.gage[slot] = 0;
            v.glen[slot] = grainLen;
            v.gpanL[slot] = pan > 0.0f ? 1.0f - pan : 1.0f;
            v.gpanR[slot] = pan < 0.0f ? 1.0f + pan : 1.0f;
            v.gpitch[slot] = (ctx.playDirMode == PlayDir::Reverse) ? -pmul
                           : (ctx.playDirMode == PlayDir::PingPong ? (((v.pingToggle++ & 1) != 0) ? -pmul : pmul) : pmul);
            v.gon[slot] = true;
            v.gcount = interval;
            v.lastGrainPos = gp;
        }
        --v.gcount;

        const float envVal = v.env.getNextSample();
        v.lastEnv = envVal;
        if (ctx.polyFilt && (s & 15) == 0) updateVoiceFilter (envVal);
        const float e = envVal * v.gain * v.stealFade * normGain;

        float l = 0.0f, r = 0.0f;
        int minAge = 1 << 30;
        for (int g = 0; g < Voice::kMaxGrains; ++g)
        {
            if (! v.gon[g]) continue;
            const int gL = juce::jmax (1, v.glen[g]);
            const float ph = (float) v.gage[g] / (float) gL;
            float w = 0.0f;
            if (ctx.engine == EngineMode::HitGrains)
            {
                // Sharp percussive attack, fast rational exponential-like decay (zero per-sample exp)
                if (ph < 0.04f)
                    w = ph * 25.0f;
                else
                {
                    const float u = ph * (3.5f - ctx.modP3 * 2.0f);
                    w = 1.0f / (1.0f + u + 0.5f * u * u);
                }
            }
            else
            {
                w = hannLut (ph);
            }
            float gl, gr;
            double gp = v.gpos[g];
            while (gp >= len) gp -= len;
            while (gp < 0.0) gp += len;
            if (v.gage[g] < minAge) { minAge = v.gage[g]; v.lastGrainPos = gp; }
            readZoneHermite (c0, c1, len, false, 0, len, len - 1, gp, gl, gr);
            l += gl * w * v.gpanL[g];
            r += gr * w * v.gpanR[g];
            v.gpos[g] += v.inc * (double) v.gpitch[g];
            if (++v.gage[g] >= gL) v.gon[g] = false;
        }

        if (ctx.polyFilt) v.filter.process (l, r, ctx.ftype);
        L[s] += l * e * v.panL;
        R[s] += r * e * v.panR;
        if (v.stealStep > 0.0f)
        {
            v.stealFade -= v.stealStep;
            if (v.stealFade <= 0.0f) { v.zone = nullptr; break; }
        }
        if (! v.env.isActive()) { v.zone = nullptr; break; }
    }
}

void SojuProcessor::renderVoices (juce::AudioBuffer<float>& out, int start, int num, const VoiceRenderCtx& ctx)
{
    if (num <= 0) return;
    auto* L = out.getWritePointer (0, start);
    auto* R = out.getWritePointer (1, start);
    const float decS = decaySec (*pDecay);
    const float susL = juce::jlimit (0.0f, 1.0f, *pSustain / 100.0f);
    const float relS = releaseSec (*pRelease);
    const bool sync = syncOn() && hostKnown.load();
    const float host = hostBpm.load();
    const double glideCoeff = (ctx.glideSec > 0.001f)
        ? std::exp (-1.0 / (ctx.glideSec * sr)) : 0.0;

    for (auto& v : voices)
    {
        if (! v.active()) continue;
        switch (ctx.engine)
        {
            case EngineMode::Classic:
                renderClassicVoice (v, L, R, num, sync, host, decS, susL, relS, (ctx.modP2 - 0.5f) * 2.0f, glideCoeff, ctx);
                break;
            case EngineMode::Sample:
                renderSampleVoice (v, L, R, num, decS, susL, relS, glideCoeff, ctx);
                break;
            case EngineMode::ScanGrains:
            case EngineMode::CloudGrains:
            case EngineMode::HitGrains:
                renderGranularVoice (v, L, R, num, decS, susL, relS, glideCoeff, host, ctx);
                break;
        }
    }
}

void SojuProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear();
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n <= 0)
    {
        midi.clear();
        return;
    }

    if (hasPending.load (std::memory_order_acquire))
    {
        const juce::SpinLock::ScopedTryLockType sl (swapLock);
        if (sl.isLocked() && retired == nullptr)
        {
            retired = std::move (active);
            active = std::move (pending);
            hasPending.store (false, std::memory_order_release);
            loopsInPatch = active && active->hasLoops;
            for (auto& v : voices) v.zone = nullptr;
            notifyLoaded = true;
        }
    }

    bool hostPlayingNow = false;
    double hostPpqNow = 0.0;
    {
        bool known = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto bpm = pos->getBpm()) { hostBpm = (float) *bpm; known = true; }
                hostPlayingNow = pos->getIsPlaying();
                if (auto ppq = pos->getPpqPosition()) hostPpqNow = *ppq;
            }
        hostKnown = known;
    }

    // ---- Evaluate MicroFreak modulators ----
    const auto cycMode = (CycMode) juce::jlimit (0, 2, (int) std::round (pCMode->load()));
    const float cycVal = cycEnv.process (n, cycMode,
                                         cycTimeSec (pCRise->load() / 100.0f),
                                         cycTimeSec (pCFall->load() / 100.0f),
                                         pCShape->load() / 100.0f,
                                         pCAmt->load() / 100.0f);
    const auto lfoShape = (LfoShape) juce::jlimit (0, 5, (int) std::round (pLShape->load()));
    const float lfoVal = modLfo.process (n, lfoShape, pLRate->load() / 100.0f,
                                         pLSync->load() > 0.5f, hostBpm.load());
    float envPeak = 0.0f;
    for (auto& v : voices)
        if (v.active() && v.lastEnv > envPeak) envPeak = v.lastEnv;

    pressSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, juce::jmax (modWheel, aftertouch)));
    pressSmooth.skip (n - 1);
    const float pressVal = pressSmooth.getNextValue();

    ccCutSmooth.setTargetValue (ccCutOct);
    ccCutSmooth.skip (n - 1);
    const float ccCutVal = ccCutSmooth.getNextValue();

    ccResSmooth.setTargetValue (ccResAdd);
    ccResSmooth.skip (n - 1);
    const float ccResVal = ccResSmooth.getNextValue();

    const float srcVals[kModSources] = { cycVal, envPeak, lfoVal, pressVal, lastKeyVel };
    for (int s = 0; s < kModSources; ++s)
        uiModSrc[(size_t) s].store (srcVals[s], std::memory_order_relaxed);

    float mat[kModSources][kModDests] = {};
    float dest[kModDests] = {};
    for (int s = 0; s < kModSources; ++s)
        for (int d = 0; d < kModDests; ++d)
        {
            const float w = pMod[(size_t) s][(size_t) d]->load() / 100.0f;
            mat[s][d] = w;
            dest[d] += srcVals[s] * w;
        }
    for (int d = 0; d < kModDests; ++d)
        uiModDest[(size_t) d].store (dest[d], std::memory_order_relaxed);

    VoiceRenderCtx vctx;
    vctx.engine = (EngineMode) juce::jlimit (0, 4, (int) std::round (pEngine->load()));
    vctx.modP1 = juce::jlimit (0.0f, 1.0f, pP1->load() / 100.0f + dest[1]);
    vctx.modP2 = juce::jlimit (0.0f, 1.0f, pP2->load() / 100.0f + dest[2]);
    vctx.modP3 = juce::jlimit (0.0f, 1.0f, pP3->load() / 100.0f + dest[3]);
    curModP1 = vctx.modP1;
    vctx.modPitchSemi = dest[0] * 24.0f;
    vctx.vmode = (VoiceMode) juce::jlimit (0, 3, (int) std::round (pVMode->load()));
    vctx.glideSec = glideTimeSec (pGlide->load() / 100.0f);
    vctx.octaveSemi = juce::jlimit (-2, 2, (int) std::round (pOct->load())) * 12;
    vctx.playDirMode = (PlayDir) juce::jlimit (0, 2, (int) std::round (pPlayDir->load()));
    vctx.polyFilt = pPolyFilt->load() > 0.5f;
    vctx.ftype = (FilterType) juce::jlimit (0, 2, (int) std::round (pFType->load()));
    vctx.baseCut = toneHz (*pTone);
    vctx.fenvAmt = pFEnv->load() / 100.0f;
    vctx.modCutOct = dest[4] * 5.0f + ccCutVal;
    vctx.resBase01 = pRes->load() / 100.0f + ccResVal;
    vctx.resModSum = dest[5];
    const float resNorm = juce::jlimit (0.0f, 1.0f, vctx.resBase01 + vctx.resModSum);
    vctx.targetQ = 0.707f + resNorm * resNorm * 8.3f;
    vctx.keyTrack01 = juce::jlimit (0.0f, 1.0f, pKeyTrk->load() / 100.0f);
    vctx.envPeak = envPeak;
    vctx.lastKeyVel = lastKeyVel;
    for (int s = 0; s < kModSources; ++s)
        for (int d = 0; d < kModDests; ++d)
            vctx.mat[s][d] = mat[s][d];

    const auto engine = vctx.engine;
    const float modP3 = vctx.modP3;
    const bool polyFilt = vctx.polyFilt;
    const auto ftype = vctx.ftype;
    const float baseCut = vctx.baseCut;
    const float fenvAmt = vctx.fenvAmt;
    const float modCutOct = vctx.modCutOct;
    const float targetQ = vctx.targetQ;

    // ---- Handle MIDI + Sample-Accurate Arpeggiator ----
    const bool arpOn = pArpOn->load() > 0.5f;
    const bool arpHold = pArpHold->load() > 0.5f;
    arp.setHold (arpHold);

    Arpeggiator::Settings as;
    as.mode = (ArpMode) juce::jlimit (0, 3, (int) std::round (pArpMode->load()));
    as.rateIdx = juce::jlimit (0, 5, (int) std::round (pArpRate->load()));
    as.octaves = juce::jlimit (1, 4, (int) std::round (pArpOct->load()));
    as.gate01 = juce::jlimit (0.1f, 1.0f, pArpGate->load() / 100.0f);
    as.spice01 = juce::jlimit (0.0f, 1.0f, pArpSpice->load() / 100.0f);
    as.diceSeed = (uint32_t) juce::jlimit (0, 9999, (int) std::round (pArpDice->load()));
    as.bpm = hostBpm.load();
    as.hostPlaying = hostPlayingNow;
    as.ppqPos = hostPpqNow;

    std::array<ArpEvent, Arpeggiator::kMaxEvents> arpEvents {};
    int arpEvCount = 0;

    if (prevArpOn && ! arpOn)
    {
        arp.releaseActive (0, arpEvents, arpEvCount);
        arp.allNotesOff (arpEvents, arpEvCount);
    }
    prevArpOn = arpOn;

    auto runArpSlice = [&] (int from, int to)
    {
        if (to <= from) return;
        std::array<ArpEvent, Arpeggiator::kMaxEvents> subEvs {};
        int subCount = 0;
        Arpeggiator::Settings sub = as;
        sub.ppqPos = hostPpqNow + ((double) from / sr) * ((double) as.bpm / 60.0);
        arp.processBlock (to - from, sub, subEvs, subCount);
        uiArpStep.store (arp.currentStep(), std::memory_order_relaxed);
        int cur = from;
        for (int i = 0; i < subCount; ++i)
        {
            const auto& ev = subEvs[(size_t) i];
            const int evAt = juce::jlimit (cur, to, from + ev.sampleOffset);
            if (evAt > cur)
            {
                renderVoices (buffer, cur, evAt - cur, vctx);
                cur = evAt;
            }
            if (ev.isNoteOn) startVoice (ev.note, ev.velocity, evAt, false);
            else stopNote (ev.note);
        }
        if (cur < to)
            renderVoices (buffer, cur, to - cur, vctx);
    };

    int done = 0;
    if (! arpOn && arpEvCount > 0)
    {
        for (int i = 0; i < arpEvCount; ++i)
        {
            const auto& ev = arpEvents[(size_t) i];
            if (ev.isNoteOn) startVoice (ev.note, ev.velocity, 0, false);
            else stopNote (ev.note);
        }
    }

    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        const int at = juce::jlimit (done, n, m.samplePosition);
        if (at > done)
        {
            if (arpOn) runArpSlice (done, at);
            else renderVoices (buffer, done, at - done, vctx);
            done = at;
        }
        if (msg.isNoteOn()) handleNoteOn (msg.getNoteNumber(), msg.getVelocity(), at);
        else if (msg.isNoteOff()) handleNoteOff (msg.getNoteNumber());
        else if (msg.isSustainPedalOn()) sustainPedal = true;
        else if (msg.isSustainPedalOff())
        {
            sustainPedal = false;
            for (auto& v : voices) if (v.active() && v.sustained) { v.sustained = false; v.env.noteOff(); }
            if (heldPhysicalNotes() == 0) cycEnv.release();
        }
        else if (msg.isPitchWheel()) bend = (float) (msg.getPitchWheelValue() - 8192) / 8192.0f;
        else if (msg.isControllerOfType (1)) modWheel = (float) msg.getControllerValue() / 127.0f;
        else if (msg.isControllerOfType (74)) ccCutOct = ((float) msg.getControllerValue() - 64.0f) / 64.0f * 3.0f;
        else if (msg.isControllerOfType (71)) ccResAdd = (float) msg.getControllerValue() / 127.0f * 0.8f;
        else if (msg.isChannelPressure()) aftertouch = (float) msg.getChannelPressureValue() / 127.0f;
        else if (msg.isAftertouch()) aftertouch = (float) msg.getAfterTouchValue() / 127.0f;
        else if (msg.isAllNotesOff()) handleAllNotesOff (false);
        else if (msg.isAllSoundOff()) handleAllNotesOff (true);
    }

    if (done < n)
    {
        if (arpOn) runArpSlice (done, n);
        else renderVoices (buffer, done, n - done, vctx);
    }

    // ---- fx ----
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    hp.process (ctx);

    // Classic mode TILT EQ (-6 dB .. +6 dB around 900 Hz; completely bypassed at neutral 50%)
    const float tiltTarget = (engine == EngineMode::Classic) ? (modP3 - 0.5f) * 2.0f : 0.0f;
    tiltSmooth.setTargetValue (tiltTarget);
    if (std::abs (tiltTarget) > 0.002f || std::abs (tiltSmooth.getCurrentValue()) > 0.002f)
    {
        const float a = std::exp (-2.0f * juce::MathConstants<float>::pi * 900.0f / (float) sr);
        auto* d0 = buffer.getWritePointer (0);
        auto* d1 = buffer.getWritePointer (1);
        for (int s = 0; s < n; ++s)
        {
            const float t = tiltSmooth.getNextValue();
            const float gHi = std::pow (2.0f, t * 0.5f);
            const float gLo = 1.0f / gHi;
            tiltState[0] = d0[s] + a * (tiltState[0] - d0[s]);
            tiltState[1] = d1[s] + a * (tiltState[1] - d1[s]);
            d0[s] = tiltState[0] * gLo + (d0[s] - tiltState[0]) * gHi;
            d1[s] = tiltState[1] * gLo + (d1[s] - tiltState[1]) * gHi;
        }
    }
    else
    {
        tiltSmooth.skip (n);
    }

    // Character / Waveshaper stage (Warm / Fold / Crush — smoothed per sample, zero CPU when drive == 0)
    const float driveTarget = juce::jlimit (0.0f, 1.0f, pDrive->load() / 100.0f);
    driveSmooth.setTargetValue (driveTarget);
    if (driveTarget > 0.002f || driveCur > 0.002f)
    {
        driveSmooth.skip (n - 1);
        const float driveEnd = driveSmooth.getNextValue();
        const auto dmode = (DriveMode) juce::jlimit (0, 2, (int) std::round (pDMode->load()));
        auto* d0 = buffer.getWritePointer (0);
        auto* d1 = buffer.getWritePointer (1);
        applyCharacterBlock (d0, d1, n, driveCur, driveEnd, dmode, crushHold, crushCounter);
    }
    else
    {
        driveSmooth.skip (n);
        driveCur = 0.0f;
    }

    // Shared paraphonic 12 dB/oct SVF filter (bypassed when per-voice POLY filter is enabled)
    if (! polyFilt)
    {
        if (ftype != lastFilterType)
        {
            lastFilterType = ftype;
            if (ftype == FilterType::LP) lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
            else if (ftype == FilterType::BP) lp.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
            else lp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        }

        const float envOct = fenvAmt * envPeak * 4.5f;
        const float targetCut = juce::jlimit (20.0f, (float) (sr * 0.45), baseCut * std::pow (2.0f, envOct + modCutOct));
        cutoff.setTargetValue (targetCut);
        resSmooth.setTargetValue (targetQ);
        const bool applyDrive = targetQ > 2.2f;
        auto* d0 = buffer.getWritePointer (0);
        auto* d1 = buffer.getWritePointer (1);
        for (int s = 0; s < n; ++s)
        {
            const float c = cutoff.getNextValue();
            const float q = resSmooth.getNextValue();
            if ((s & 15) == 0)
            {
                lp.setCutoffFrequency (c);
                lp.setResonance (q);
            }
            float y0 = lp.processSample (0, d0[s]);
            float y1 = lp.processSample (1, d1[s]);
            if (applyDrive)
            {
                y0 = std::tanh (y0 * 1.15f) * 0.9f;
                y1 = std::tanh (y1 * 1.15f) * 0.9f;
            }
            d0[s] = y0;
            d1[s] = y1;
        }
    }

    // Chorus (smoothed mix + bypass when silent + only update when changed)
    const float targetChorus = juce::jlimit (0.0f, 0.85f, (*pMotion / 100.0f + dest[6] * 0.5f) * 0.7f);
    chorusMix.setTargetValue (targetChorus);
    if (targetChorus > 1e-4f || chorusMix.getCurrentValue() > 1e-4f)
    {
        chorusMix.skip (n - 1);
        const float cmix = chorusMix.getNextValue();
        if (std::abs (cmix - lastChorusMix) > 1e-4f)
        {
            lastChorusMix = cmix;
            chorus.setMix (cmix);
        }
        chorus.process (ctx);
    }
    else
    {
        chorusMix.skip (n);
    }

    // Echo: dotted eighth synced to host tempo, smoothed fractional taps, branch-wrapped ring buffer, bypassed when silent
    {
        const float targetEcho = juce::jlimit (0.0f, 0.65f, (*pEcho / 100.0f + dest[6] * 0.4f) * 0.45f);
        echoWet.setTargetValue (targetEcho);
        const double beat = 60.0 / juce::jlimit (40.0f, 240.0f, hostBpm.load());
        const int N = delayBuf.getNumSamples();
        const float dlTarget = (float) juce::jlimit (1, N - 2, (int) (beat * 0.75 * sr));
        const float drTarget = (float) juce::jlimit (1, N - 2, (int) (dlTarget * 1.02f));
        delaySampsL.setTargetValue (dlTarget);
        delaySampsR.setTargetValue (drTarget);

        if (targetEcho > 1e-4f || echoWet.getCurrentValue() > 1e-4f)
            echoTailSamples = (int) (sr * 2.5);

        if (echoTailSamples > 0)
        {
            if (targetEcho <= 1e-4f && echoWet.getCurrentValue() <= 1e-4f)
                echoTailSamples = juce::jmax (0, echoTailSamples - n);
            const float fb = 0.38f;
            const float a = std::exp (-2.0f * juce::MathConstants<float>::pi * 4200.0f / (float) sr);
            auto* b0 = delayBuf.getWritePointer (0);
            auto* b1 = delayBuf.getWritePointer (1);
            auto* d0 = buffer.getWritePointer (0);
            auto* d1 = buffer.getWritePointer (1);

            auto readFrac = [N] (const float* buf, int writePos, float delayS) noexcept -> float
            {
                float rp = (float) writePos - delayS;
                if (rp < 0.0f) rp += (float) N;
                int i0 = (int) rp;
                if (i0 >= N) i0 -= N;
                else if (i0 < 0) i0 = 0;
                int i1 = i0 + 1;
                if (i1 >= N) i1 = 0;
                const float f = rp - (float) ((int) rp);
                return buf[i0] + f * (buf[i1] - buf[i0]);
            };

            for (int s = 0; s < n; ++s)
            {
                const float dl = delaySampsL.getNextValue();
                const float dr = delaySampsR.getNextValue();
                const float yl = readFrac (b0, delayWrite, dl);
                const float yr = readFrac (b1, delayWrite, dr);
                fbState[0] = yl + a * (fbState[0] - yl);
                fbState[1] = yr + a * (fbState[1] - yr);
                b0[delayWrite] = d0[s] + fbState[0] * fb;
                b1[delayWrite] = d1[s] + fbState[1] * fb;
                const float w = echoWet.getNextValue();
                d0[s] += yl * w;
                d1[s] += yr * w;
                if (++delayWrite >= N) delayWrite = 0;
            }
        }
        else
        {
            echoWet.skip (n);
            delaySampsL.skip (n);
            delaySampsR.skip (n);
        }
    }

    // Reverb (only update params on change; bypass when space is 0 and tail finished)
    {
        const float sp = juce::jlimit (0.0f, 1.0f, *pSpace / 100.0f + dest[6] * 0.5f);
        if (std::abs (sp - lastSpaceParam) > 1e-4f)
        {
            lastSpaceParam = sp;
            juce::dsp::Reverb::Parameters rp;
            rp.roomSize = 0.55f + 0.38f * sp;
            rp.damping = 0.45f;
            rp.wetLevel = 0.36f * sp;
            rp.dryLevel = 1.0f;
            rp.width = 1.0f;
            reverb.setParameters (rp);
        }
        if (sp > 1e-4f)
        {
            reverbTailSamples = (int) (sr * 3.0);
            reverb.process (ctx);
        }
        else if (reverbTailSamples > 0)
        {
            reverbTailSamples = juce::jmax (0, reverbTailSamples - n);
            reverb.process (ctx);
        }
    }

    volSmooth.setTargetValue (juce::Decibels::decibelsToGain (pVolume->load()));
    volSmooth.applyGain (buffer, n);
    // Stereo-linked peak limiting after master gain. Hold through low-frequency
    // cycles, then release gradually across blocks without adding MIDI latency.
    constexpr float ceiling = 0.8f;
    float blkPkL = 0.0f, blkPkR = 0.0f;
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float left = std::isfinite (outL[i]) ? outL[i] : 0.0f;
        const float right = std::isfinite (outR[i]) ? outR[i] : 0.0f;
        const float peak = juce::jmax (std::abs (left), std::abs (right));
        if (outputHold > 0)
            --outputHold;
        else
            outputGain += (1.0f - outputGain) * outputRecovery;

        if (peak * outputGain > ceiling)
        {
            outputGain = ceiling / peak;
            outputHold = outputHoldLength;
        }
        outL[i] = left * outputGain;
        outR[i] = right * outputGain;
        blkPkL = juce::jmax (blkPkL, std::abs (outL[i]));
        blkPkR = juce::jmax (blkPkR, std::abs (outR[i]));
    }

    // Lock-free UI telemetry: stereo peak meters with smooth decay + active voice count & playhead
    const float decay = std::exp (-((float) n / (float) sr) / 0.14f);
    uiPeakL.store (juce::jmax (blkPkL, uiPeakL.load (std::memory_order_relaxed) * decay), std::memory_order_relaxed);
    uiPeakR.store (juce::jmax (blkPkR, uiPeakR.load (std::memory_order_relaxed) * decay), std::memory_order_relaxed);

    int activeCount = 0;
    uint64_t newestAge = 0;
    float playPos = -1.0f;
    for (const auto& v : voices)
    {
        if (! v.active()) continue;
        ++activeCount;
        if (v.age >= newestAge && v.zone != nullptr)
        {
            newestAge = v.age;
            const int zlen = v.zone->data.getNumSamples();
            if (zlen > 0)
            {
                const double rawPos = (engine >= EngineMode::ScanGrains) ? v.lastGrainPos
                                    : (v.useStretch ? v.vt : v.pos);
                playPos = juce::jlimit (0.0f, 1.0f, (float) (rawPos / (double) zlen));
            }
        }
    }
    uiActiveVoices.store (activeCount, std::memory_order_relaxed);
    uiPlayPos.store (playPos, std::memory_order_relaxed);

    midi.clear();
}

void SojuProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    {
        const juce::ScopedLock sl (stateLock);
        if (pack) xml->setAttribute ("pack", pack->folder.getFileName());
        xml->setAttribute ("patch", patchIndex);
        if (customSamplePath.isNotEmpty())
        {
            xml->setAttribute ("customSample", customSamplePath);
            xml->setAttribute ("customRoot", customSampleRoot.load (std::memory_order_relaxed));
        }
    }
    copyXmlToBinary (*xml, dest);
}

void SojuProcessor::selectPackByName (const juce::String& packName, int patch)
{
    rescanPacks();
    for (int i = 0; i < (int) packs.size(); ++i)
        if (packs[(size_t) i].getFileName() == packName)
        {
            selectPack (i, patch, false);
            return;
        }
}

void SojuProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml == nullptr || ! xml->hasTagName (params.state.getType()))
        return;
    // Prevent any pending constructor load from overwriting restored parameter values
    applyDefaultsOnLoad = false;
    params.replaceState (juce::ValueTree::fromXml (*xml));
    const auto packName = xml->getStringAttribute ("pack");
    const int patch = xml->getIntAttribute ("patch", 0);
    const auto customPath = xml->getStringAttribute ("customSample");
    const int customRoot = xml->getIntAttribute ("customRoot", -1);

    if (customPath.isNotEmpty())
    {
        bool sameCustom = false;
        {
            const juce::ScopedLock sl (stateLock);
            sameCustom = (customSamplePath == customPath)
                      && (customRoot < 0 || customSampleRoot.load (std::memory_order_relaxed) == customRoot);
        }
        if (sameCustom)
            return; // zero-dropout A/B compare on same custom sample

        auto f = juce::File (customPath);
        if (f.existsAsFile())
        {
            auto* mm = juce::MessageManager::getInstanceWithoutCreating();
            if (mm == nullptr || mm->isThisTheMessageThread())
                loadUserSample (f, customRoot);
            else
            {
                auto alive = aliveFlag;
                juce::MessageManager::callAsync ([this, alive, f, customRoot] { if (alive->load (std::memory_order_acquire)) loadUserSample (f, customRoot); });
            }
            return;
        }
    }
    if (packName.isEmpty())
        return;

    bool samePackPatch = false;
    {
        const juce::ScopedLock sl (stateLock);
        samePackPatch = pack != nullptr
                     && pack->folder.getFileName() == packName
                     && patchIndex == patch
                     && customSamplePath.isEmpty();
    }
    if (samePackPatch)
        return; // zero-dropout A/B compare on same pack patch

    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    if (mm == nullptr || mm->isThisTheMessageThread())
    {
        selectPackByName (packName, patch);
    }
    else
    {
        auto alive = aliveFlag;
        juce::MessageManager::callAsync ([this, alive, packName, patch]
        {
            if (alive->load (std::memory_order_acquire))
                selectPackByName (packName, patch);
        });
    }
}

juce::AudioProcessorEditor* SojuProcessor::createEditor() { return new SojuEditor (*this); }
} // namespace soju
