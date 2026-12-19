// Automated C++ verification tests for soju + MicroFreak capabilities
#include "../Source/PluginProcessor.h"
#include <juce_events/juce_events.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace
{
constexpr double kSR = 44100.0;
constexpr int kBlk = 256;

struct TestHead : juce::AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (bpm);
        p.setPpqPosition (ppq);
        p.setIsPlaying (true);
        return p;
    }
};

struct Stats
{
    float peak = 0.0f;
    float rms = 0.0f;
    bool finite = true;
    int zeroCrossings = 0;
};

static int gFails = 0;
static int gPasses = 0;

static void check (bool cond, const char* msg)
{
    if (cond)
    {
        ++gPasses;
        std::printf ("  [PASS] %s\n", msg);
    }
    else
    {
        ++gFails;
        std::printf ("  [FAIL] %s\n", msg);
    }
}

static void setParam (soju::SojuProcessor& p, const char* id, float value)
{
    auto* prm = p.params.getParameter (id);
    if (prm != nullptr)
        prm->setValueNotifyingHost (prm->convertTo0to1 (value));
}

static float getParamRaw (soju::SojuProcessor& p, const char* id)
{
    auto* r = p.params.getRawParameterValue (id);
    return r ? r->load() : 0.0f;
}

static std::shared_ptr<soju::Patch> makeSinePatch (double freq = 220.0, int numSamples = 44100,
                                                   int chokeGroup = 0, bool dualLayer = false)
{
    auto patch = std::make_shared<soju::Patch>();
    patch->name = "Test Sine";
    patch->gain = 0.8f;
    patch->velocity = 0.5f;

    auto addZone = [&] (float f, float gain)
    {
        soju::Zone z;
        z.sampleRate = kSR;
        z.root = 60;
        z.lo = 0;
        z.hi = 127;
        z.vlo = 0;
        z.vhi = 127;
        z.gain = gain;
        z.group = chokeGroup;
        z.data.setSize (2, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const float s = (float) (0.45 * std::sin (2.0 * juce::MathConstants<double>::pi * f * (double) i / kSR)
                          + 0.20 * std::sin (4.0 * juce::MathConstants<double>::pi * f * (double) i / kSR)
                          + 0.12 * std::sin (8.0 * juce::MathConstants<double>::pi * f * (double) i / kSR));
            z.data.setSample (0, i, s);
            z.data.setSample (1, i, s);
        }
        z.loopStart = 0;
        z.loopEnd = numSamples - 1;
        patch->zones.push_back (std::move (z));
    };

    addZone ((float) freq, 1.0f);
    if (dualLayer)
        addZone ((float) (freq * 1.5), 0.7f);
    patch->buildKeymap();
    return patch;
}

static Stats renderNotes (soju::SojuProcessor& p, const std::vector<int>& notes, int numBlocks,
                          int releaseBlock = -1, bool sendAllSoundOff = false)
{
    juce::AudioBuffer<float> blk (2, kBlk);
    double sumSq = 0.0;
    int totalSamples = 0;
    float prev = 0.0f;
    Stats st;

    for (int b = 0; b < numBlocks; ++b)
    {
        juce::MidiBuffer m;
        if (b == 0)
            for (int n : notes)
                m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        if (releaseBlock >= 0 && b == releaseBlock)
        {
            if (sendAllSoundOff)
                m.addEvent (juce::MidiMessage::allSoundOff (1), 0);
            else
                for (int n : notes)
                    m.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        }
        p.processBlock (blk, m);
        for (int s = 0; s < kBlk; ++s)
        {
            const float l = blk.getSample (0, s);
            const float r = blk.getSample (1, s);
            if (! std::isfinite (l) || ! std::isfinite (r)) st.finite = false;
            const float mval = 0.5f * (l + r);
            st.peak = std::max (st.peak, std::max (std::abs (l), std::abs (r)));
            sumSq += (double) mval * mval;
            if ((prev <= 0.0f && mval > 0.0f) || (prev >= 0.0f && mval < 0.0f)) ++st.zeroCrossings;
            prev = mval;
            ++totalSamples;
        }
    }
    st.rms = totalSamples > 0 ? (float) std::sqrt (sumSq / (double) totalSamples) : 0.0f;
    return st;
}

// ---- tempo-sync test helpers -------------------------------------------------
enum class LoopKind { Tone, Clicks, BarClick };

// A 4-beat loop recorded at 120 BPM (2 s at 44.1 kHz). Tone: a steady harmonic tone whose
// period divides the loop exactly, so the loop itself is seamless. Clicks: a noise burst on
// every 16th. BarClick: one burst on the downbeat only.
static std::shared_ptr<soju::Patch> makeTempoLoop (LoopKind kind, bool sliced, bool oneshot = false)
{
    const int n = 88200, step = n / 16;
    auto patch = std::make_shared<soju::Patch>();
    patch->name = "Test Loop";
    patch->gain = 0.4f;
    patch->velocity = 0.0f;
    patch->oneshot = oneshot;
    patch->hasLoops = true;
    soju::Zone z;
    z.sampleRate = kSR; z.root = 60; z.lo = 0; z.hi = 127; z.fixed = true;
    z.bpm = 120.0f; z.beats = 4.0f;
    z.data.setSize (2, n);
    z.data.clear();
    if (kind == LoopKind::Tone)
    {
        for (int i = 0; i < n; ++i)
        {
            const double t = 2.0 * juce::MathConstants<double>::pi * 110.0 * (double) i / kSR;
            const float x = (float) (0.40 * std::sin (t) + 0.18 * std::sin (2.0 * t + 0.7) + 0.10 * std::sin (3.0 * t + 1.9));
            z.data.setSample (0, i, x); z.data.setSample (1, i, x);
        }
    }
    else
    {
        uint32_t rng = 12345u;
        const int hits = kind == LoopKind::Clicks ? 16 : 1;
        for (int k = 0; k < hits; ++k)
            for (int i = 0; i < 2205; ++i)
            {
                rng = rng * 1664525u + 1013904223u;
                const float nz = (float) ((rng >> 8) & 0xffff) / 32768.0f - 1.0f;
                const float x = 0.7f * nz * std::exp (-(float) i / 350.0f);
                z.data.setSample (0, k * step + i, x); z.data.setSample (1, k * step + i, x);
            }
    }
    z.loopStart = 0; z.loopEnd = n - 1;
    if (sliced)
        for (int k = 0; k < (kind == LoopKind::Tone ? 8 : 16); ++k)
            z.slices.push_back (k * (kind == LoopKind::Tone ? 2 * step : step));
    patch->zones.push_back (std::move (z));
    patch->buildKeymap();
    return patch;
}

// Hold one note for `seconds` (note-off at `offAt` seconds if >= 0); hostBpm <= 0 renders with no host tempo.
static std::vector<float> renderLoop (std::shared_ptr<soju::Patch> patch, double hostBpm, double seconds, double offAt = -1.0,
                                      double bpmAfterOneSecond = 0.0)
{
    soju::SojuProcessor p;
    p.prepareToPlay (kSR, kBlk);
    p.setActivePatchForTests (patch);
    for (auto* id : { "attack", "motion", "space", "echo" }) setParam (p, id, 0.0f);
    setParam (p, "release", 10.0f);
    TestHead head;
    head.bpm = hostBpm;
    if (hostBpm > 0) p.setPlayHead (&head);
    juce::AudioBuffer<float> blk (2, kBlk);
    { juce::MidiBuffer m; p.processBlock (blk, m); }   // settle parameter smoothing before the note
    std::vector<float> out;
    const int total = (int) (seconds * kSR), off = offAt >= 0 ? (int) (offAt * kSR) : -1;
    for (int pos = 0; pos < total; pos += kBlk)
    {
        juce::MidiBuffer m;
        if (pos == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        if (bpmAfterOneSecond > 0 && pos >= 44100) head.bpm = bpmAfterOneSecond;
        if (off >= pos && off < pos + kBlk) m.addEvent (juce::MidiMessage::noteOff (1, 60), off - pos);
        p.processBlock (blk, m);
        head.ppq += (double) kBlk / kSR * head.bpm / 60.0;
        for (int i = 0; i < kBlk; ++i) out.push_back (blk.getSample (0, i));
    }
    return out;
}

static float rmsOf (const std::vector<float>& x, int a, int b)
{
    double acc = 0; a = std::max (0, a); b = std::min ((int) x.size(), b);
    for (int i = a; i < b; ++i) acc += (double) x[(size_t) i] * x[(size_t) i];
    return b > a ? (float) std::sqrt (acc / (b - a)) : 0.0f;
}

static float maxStepOf (const std::vector<float>& x, int a, int b)
{
    float m = 0; b = std::min ((int) x.size(), b);
    for (int i = std::max (1, a); i < b; ++i) m = std::max (m, std::abs (x[(size_t) i] - x[(size_t) i - 1]));
    return m;
}

// Sample positions where a burst starts: level crosses 30% of the peak after 20 ms of quiet.
static std::vector<int> hitsOf (const std::vector<float>& x)
{
    float pk = 0; for (float v : x) pk = std::max (pk, std::abs (v));
    std::vector<int> out; int last = -100000;
    for (int i = 0; i < (int) x.size(); ++i)
        if (std::abs (x[(size_t) i]) > 0.3f * pk)
        {
            if (i - last > 882) out.push_back (i);
            last = i;
        }
    return out;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("=== soju + MicroFreak DSP Test Suite ===\n");

    // 1. Pack loading & bounds clamping (out-of-range start/loop JSON)
    std::printf ("1. Pack bounds clamping\n");
    {
        auto tmpDir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("soju_bounds_test");
        tmpDir.deleteRecursively();
        tmpDir.createDirectory();
        auto wavFile = tmpDir.getChildFile ("tone.wav");
        {
            juce::AudioBuffer<float> buf (1, 1024);
            for (int i = 0; i < 1024; ++i) buf.setSample (0, i, 0.5f * std::sin (0.1f * (float) i));
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (wavFile), kSR, 1, 16, {}, 0));
            w->writeFromAudioSampleBuffer (buf, 0, 1024);
        }
        auto pj = juce::String (
            R"({"name":"Bounds","patches":[{"name":"BadLoop","zones":[)"
            R"({"file":"tone.wav","start":-50,"loop":[20,999999],"xfade":500},)"
            R"({"file":"tone.wav","start":999999,"loop":[0,500]})"
            R"(]}]})");
        tmpDir.getChildFile ("pack.json").replaceWithText (pj);
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        auto pk = soju::Pack::open (tmpDir);
        check (pk != nullptr, "Pack opens cleanly");
        auto patch = pk ? pk->loadPatch (0, fm) : nullptr;
        check (patch != nullptr && patch->zones.size() == 1, "Invalid out-of-range zone skipped, bad loop clamped");
        if (patch && ! patch->zones.empty())
            check (patch->zones[0].loopEnd < patch->zones[0].data.getNumSamples(), "Clamped loopEnd stays inside buffer");
        tmpDir.deleteRecursively();
    }

    // 2. Classic playback + multi-layer choke group (layer 1 must not choke layer 0)
    std::printf ("2. Classic playback & multi-layer choke group\n");
    {
        soju::SojuProcessor p;
        p.prepareToPlay (kSR, kBlk);
        auto single = makeSinePatch (220.0, 44100, 1, false);
        auto dual   = makeSinePatch (220.0, 44100, 1, true);
        // Compare layer levels below the limiter threshold so gain reduction
        // cannot mask the extra layer. Also verify both voices directly.
        single->gain = dual->gain = 0.4f;
        p.setActivePatchForTests (single);
        auto stSingle = renderNotes (p, { 60 }, 20);
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (dual);
        auto stDual = renderNotes (p, { 60 }, 20);
        check (stSingle.finite && stSingle.rms > 0.05f, "Classic single-layer produces audio");
        check (p.getActiveVoiceCount() == 2, "Both layers remain active");
        check (stDual.peak < 0.8f, "Layer comparison stays below limiting");
        check (stDual.finite && stDual.rms > stSingle.rms * 1.1f, "Multi-layer zones sharing choke group do not cut each other");
    }

    // 3. MicroFreak engines: Sample, Scan Grains, Cloud Grains, Hit Grains
    std::printf ("3. MicroFreak sample/granular engines\n");
    for (int eng = 0; eng <= 4; ++eng)
    {
        soju::SojuProcessor p;
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (makeSinePatch (220.0, 44100));
        setParam (p, "mf_engine", (float) eng);
        setParam (p, "mf_p1", 15.0f);
        setParam (p, "mf_p2", 55.0f);
        setParam (p, "mf_p3", 65.0f);
        auto st = renderNotes (p, { 60 }, 30);
        char msg[128];
        std::snprintf (msg, sizeof (msg), "Engine '%s' renders finite non-silent audio (rms=%.3f)", soju::kEngineNames[eng], st.rms);
        check (st.finite && st.rms > 0.01f, msg);
    }

    // 4. Filter LP / BP / HP + Resonance
    std::printf ("4. Filter modes & resonance\n");
    {
        float rmsModes[3] = {};
        for (int ft = 0; ft < 3; ++ft)
        {
            soju::SojuProcessor p;
            p.prepareToPlay (kSR, kBlk);
            p.setActivePatchForTests (makeSinePatch (220.0, 44100));
            setParam (p, "tone", 50.0f);
            setParam (p, "mf_ftype", (float) ft);
            setParam (p, "mf_res", 75.0f);
            auto st = renderNotes (p, { 60 }, 24);
            rmsModes[ft] = st.rms;
            char msg[96];
            std::snprintf (msg, sizeof (msg), "Filter type %d with 75%% resonance stays finite (rms=%.3f)", ft, st.rms);
            check (st.finite && st.rms > 0.001f, msg);
        }
        check (std::abs (rmsModes[0] - rmsModes[2]) > 0.01f, "LP and HP produce distinct spectral energy");
    }

    // 5. Cycling Envelope, LFO, and Mod Matrix
    std::printf ("5. Cycling Env, LFO & Mod Matrix\n");
    {
        soju::SojuProcessor pBase, pMod;
        pBase.prepareToPlay (kSR, kBlk);
        pMod.prepareToPlay (kSR, kBlk);
        pBase.setActivePatchForTests (makeSinePatch (220.0, 44100));
        pMod.setActivePatchForTests (makeSinePatch (220.0, 44100));
        setParam (pBase, "tone", 40.0f);
        setParam (pMod, "tone", 40.0f);
        setParam (pMod, "mf_cmode", 2.0f); // Loop
        setParam (pMod, "mf_crise", 10.0f);
        setParam (pMod, "mf_cfall", 15.0f);
        setParam (pMod, "mf_lsync", 0.0f);
        setParam (pMod, "mf_lrate", 80.0f);
        setParam (pMod, "mod_2_4", 80.0f); // LFO -> Cutoff
        setParam (pMod, "mod_0_0", 25.0f); // CycEnv -> Pitch

        auto stBase = renderNotes (pBase, { 60 }, 30);
        auto stMod  = renderNotes (pMod, { 60 }, 30);
        check (stMod.finite && stMod.rms > 0.01f, "Modulated output stays finite");
        check (std::abs (stMod.rms - stBase.rms) > 0.005f || std::abs (stMod.zeroCrossings - stBase.zeroCrossings) > 5,
               "Mod Matrix (LFO->Cutoff + CycEnv->Pitch) measurably changes audio");
        check (std::abs (pMod.getModSourceLevel (0)) > 0.0f || std::abs (pMod.getModSourceLevel (2)) > 0.0f,
               "Mod telemetry exposes live modulator activity");
    }

    // 6. Arpeggiator + Spice & Dice
    std::printf ("6. Arpeggiator + Spice & Dice\n");
    {
        soju::SojuProcessor p;
        TestHead head;
        head.bpm = 140.0;
        p.setPlayHead (&head);
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (makeSinePatch (220.0, 44100));
        setParam (p, "mf_arp", 1.0f);
        setParam (p, "mf_amode", 0.0f); // Up
        setParam (p, "mf_arate", 3.0f); // 1/16
        setParam (p, "mf_aoct", 2.0f);
        setParam (p, "mf_aspice", 60.0f);
        setParam (p, "mf_adice", 42.0f);
        auto st = renderNotes (p, { 60, 64, 67 }, 45);
        check (st.finite && st.rms > 0.01f && p.getArpStep() > 1, "Arpeggiator advances steps and plays notes");

        setParam (p, "mf_arp", 0.0f);
        auto stStop = renderNotes (p, {}, 30);
        check (stStop.finite, "Disabling arp cleanly releases held arp notes without crashing");
    }

    // 7. Voice modes (Poly, Para, Mono+Glide, Unison) + AllSoundOff
    std::printf ("7. Voice modes & MIDI panic\n");
    for (int vm = 0; vm < 4; ++vm)
    {
        soju::SojuProcessor p;
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (makeSinePatch (220.0, 44100));
        setParam (p, "mf_vmode", (float) vm);
        setParam (p, "mf_glide", 40.0f);
        setParam (p, "space", 0.0f);   // isolate voice cutoff from default reverb tail
        setParam (p, "release", 100.0f); // long 8s release to confirm AllSoundOff cuts fast
        auto st = renderNotes (p, { 60, 64 }, 12, 4, true);
        char msg[128];
        std::snprintf (msg, sizeof (msg), "Voice mode %d renders cleanly and handles AllSoundOff", vm);
        check (st.finite && st.rms > 0.005f, msg);
        auto stAfter = renderNotes (p, {}, 10);
        std::snprintf (msg, sizeof (msg), "AllSoundOff silences voices quickly despite long release (peak=%.5f)", stAfter.peak);
        check (stAfter.peak < 0.01f, msg);
    }

    // 8. State round-trip
    std::printf ("8. State save/restore round-trip\n");
    {
        soju::SojuProcessor p1, p2;
        setParam (p1, "mf_engine", 3.0f);
        setParam (p1, "mf_p1", 72.5f);
        setParam (p1, "mf_ftype", 1.0f);
        setParam (p1, "mf_res", 44.0f);
        setParam (p1, "mf_arp", 1.0f);
        setParam (p1, "mf_adice", 1234.0f);
        setParam (p1, "mod_2_4", -55.0f);
        juce::MemoryBlock mb;
        p1.getStateInformation (mb);
        p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check ((int) std::round (getParamRaw (p2, "mf_engine")) == 3, "State restores engine");
        check (std::abs (getParamRaw (p2, "mf_p1") - 72.5f) < 0.1f, "State restores engine param");
        check ((int) std::round (getParamRaw (p2, "mf_ftype")) == 1, "State restores filter type");
        check (std::abs (getParamRaw (p2, "mf_res") - 44.0f) < 0.1f, "State restores resonance");
        check (getParamRaw (p2, "mf_arp") > 0.5f, "State restores arp on");
        check ((int) std::round (getParamRaw (p2, "mf_adice")) == 1234, "State restores dice seed");
        check (std::abs (getParamRaw (p2, "mod_2_4") - (-55.0f)) < 0.2f, "State restores mod matrix cell");
    }

    // 9. Guard checks: 0 samples, 1 channel, input bus rejection
    std::printf ("9. Bus & buffer guard checks\n");
    {
        soju::SojuProcessor p;
        p.prepareToPlay (kSR, kBlk);
        juce::AudioBuffer<float> zeroBuf (2, 0);
        juce::AudioBuffer<float> monoBuf (1, 64);
        juce::MidiBuffer m;
        p.processBlock (zeroBuf, m);
        p.processBlock (monoBuf, m);
        juce::AudioProcessor::BusesLayout bad;
        bad.inputBuses.add (juce::AudioChannelSet::stereo());
        bad.outputBuses.add (juce::AudioChannelSet::stereo());
        juce::AudioProcessor::BusesLayout good;
        good.outputBuses.add (juce::AudioChannelSet::stereo());
        check (! p.isBusesLayoutSupported (bad), "Rejects enabled input bus");
        check (p.isBusesLayoutSupported (good), "Accepts stereo output-only bus");
    }

    // 10. Real-time DSP performance benchmark (16-voice ScanGrains + filter + mod + FX)
    std::printf ("10. Real-time DSP performance benchmark\n");
    {
        soju::SojuProcessor p;
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (makeSinePatch (220.0, 44100));
        setParam (p, "mf_engine", 2.0f); // Scan Grains
        setParam (p, "mf_p2", 60.0f);
        setParam (p, "mf_res", 45.0f);
        setParam (p, "motion", 35.0f);
        setParam (p, "echo", 30.0f);
        setParam (p, "space", 40.0f);
        setParam (p, "mod_2_4", 60.0f);
        juce::AudioBuffer<float> blk (2, kBlk);
        const int blocks = (int) (kSR / kBlk); // ~1.0 s of audio
        auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer m;
            if (b == 0)
                for (int i = 0; i < 16; ++i)
                    m.addEvent (juce::MidiMessage::noteOn (1, 48 + i, (juce::uint8) 96), 0);
            p.processBlock (blk, m);
        }
        auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli> (t1 - t0).count();
        char msg[128];
        std::snprintf (msg, sizeof (msg), "16-voice ScanGrains + FX rendered 1s in %.1f ms (%.1fx realtime)", ms, 1000.0 / std::max (0.1, ms));
        check (ms < 250.0, msg);
    }

    // 11. Classic mode START, FINE, TILT controls
    std::printf ("11. Classic mode START / FINE / TILT macros\n");
    {
        auto renderClassic = [] (float p1, float p2, float p3) -> Stats
        {
            soju::SojuProcessor p;
            p.prepareToPlay (kSR, kBlk);
            p.setActivePatchForTests (makeSinePatch (220.0, 44100));
            setParam (p, "mf_engine", 0.0f);
            setParam (p, "mf_p1", p1);
            setParam (p, "mf_p2", p2);
            setParam (p, "mf_p3", p3);
            return renderNotes (p, { 60 }, 90);
        };
        const auto sBase  = renderClassic (0.0f, 50.0f, 50.0f);
        const auto sStart = renderClassic (60.0f, 50.0f, 50.0f);
        const auto sFine  = renderClassic (0.0f, 95.0f, 50.0f);
        const auto sTilt  = renderClassic (0.0f, 50.0f, 95.0f);
        check (sBase.finite && sStart.finite && sFine.finite && sTilt.finite, "Classic START/FINE/TILT outputs stay finite");
        check (std::abs (sFine.zeroCrossings - sBase.zeroCrossings) > 5, "Classic FINE shifts pitch measurably");
        check (std::abs (sTilt.rms - sBase.rms) > 0.005f, "Classic TILT shapes tonal balance measurably");
    }

    // 12. Per-voice POLY filter
    std::printf ("12. Per-voice POLY filter\n");
    {
        soju::SojuProcessor pPara, pPoly;
        pPara.prepareToPlay (kSR, kBlk);
        pPoly.prepareToPlay (kSR, kBlk);
        pPara.setActivePatchForTests (makeSinePatch (220.0, 44100));
        pPoly.setActivePatchForTests (makeSinePatch (220.0, 44100));
        for (auto* p : { &pPara, &pPoly })
        {
            setParam (*p, "tone", 35.0f);
            setParam (*p, "mf_ftype", 0.0f);
            setParam (*p, "mf_res", 65.0f);
            setParam (*p, "mf_fenv", 75.0f);
            setParam (*p, "attack", 5.0f);
            setParam (*p, "release", 40.0f);
        }
        setParam (pPara, "mf_polyfilt", 0.0f);
        setParam (pPoly, "mf_polyfilt", 1.0f);

        auto renderStaggered = [] (soju::SojuProcessor& p) -> Stats
        {
            juce::AudioBuffer<float> blk (2, kBlk);
            double sumSq = 0.0;
            int totalSamples = 0;
            Stats st;
            for (int b = 0; b < 32; ++b)
            {
                juce::MidiBuffer m;
                if (b == 0)  m.addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100), 0);
                if (b == 12) m.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 0);
                p.processBlock (blk, m);
                for (int s = 0; s < kBlk; ++s)
                {
                    const float l = blk.getSample (0, s), r = blk.getSample (1, s);
                    if (! std::isfinite (l) || ! std::isfinite (r)) st.finite = false;
                    const float mv = 0.5f * (l + r);
                    st.peak = std::max (st.peak, std::max (std::abs (l), std::abs (r)));
                    sumSq += (double) mv * mv;
                    ++totalSamples;
                }
            }
            st.rms = totalSamples > 0 ? (float) std::sqrt (sumSq / (double) totalSamples) : 0.0f;
            return st;
        };

        const auto sPara = renderStaggered (pPara);
        const auto sPoly = renderStaggered (pPoly);
        check (sPoly.finite && sPoly.rms > 0.005f, "POLY filter renders finite non-silent audio");
        check (std::abs (sPoly.rms - sPara.rms) > 0.001f || std::abs (sPoly.peak - sPara.peak) > 0.005f,
               "POLY per-voice filter differs from shared PARA filter");
    }

    // 13. Waveshaper Warm / Fold / Crush
    std::printf ("13. Waveshaper Warm / Fold / Crush\n");
    {
        auto renderDrive = [] (float drive, float dmode) -> Stats
        {
            soju::SojuProcessor p;
            p.prepareToPlay (kSR, kBlk);
            p.setActivePatchForTests (makeSinePatch (220.0, 44100));
            setParam (p, "mf_drive", drive);
            setParam (p, "mf_dmode", dmode);
            return renderNotes (p, { 60 }, 24);
        };
        const auto sClean = renderDrive (0.0f, 0.0f);
        const char* names[3] = { "Warm", "Fold", "Crush" };
        for (int dm = 0; dm < 3; ++dm)
        {
            const auto st = renderDrive (70.0f, (float) dm);
            char msg[128];
            std::snprintf (msg, sizeof (msg), "Drive mode '%s' at 70%% stays finite and alters audio (rms=%.3f zc=%d vs %.3f/%d)",
                           names[dm], st.rms, st.zeroCrossings, sClean.rms, sClean.zeroCrossings);
            check (st.finite && st.rms > 0.01f
                   && (std::abs (st.rms - sClean.rms) > 0.005f || std::abs (st.zeroCrossings - sClean.zeroCrossings) > 5), msg);
        }
    }

    // 14. Play direction: Forward / Reverse / Ping-Pong across Classic, Sample, Scan Grains
    std::printf ("14. Play direction Forward / Reverse / Ping-Pong\n");
    {
        const int engines[3] = { 0, 1, 2 };
        for (int eng : engines)
        {
            for (int pd = 1; pd <= 2; ++pd)
            {
                soju::SojuProcessor p;
                p.prepareToPlay (kSR, kBlk);
                p.setActivePatchForTests (makeSinePatch (220.0, 44100));
                setParam (p, "mf_engine", (float) eng);
                setParam (p, "mf_playdir", (float) pd);
                auto st = renderNotes (p, { 60 }, 30);
                char msg[128];
                std::snprintf (msg, sizeof (msg), "Engine '%s' playDir=%d renders finite non-silent audio (rms=%.3f)",
                               soju::kEngineNames[eng], pd, st.rms);
                check (st.finite && st.rms > 0.005f, msg);
            }
        }
    }

    // 15. User sample drag-and-drop loader + state round-trip
    std::printf ("15. User sample loader & state persistence\n");
    {
        auto tmpWav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("soju_user_sample_test.wav");
        tmpWav.deleteFile();
        {
            juce::AudioBuffer<float> buf (2, 22050);
            for (int i = 0; i < 22050; ++i)
            {
                const float s = (float) (0.4 * std::sin (2.0 * juce::MathConstants<double>::pi * 330.0 * (double) i / kSR));
                buf.setSample (0, i, s);
                buf.setSample (1, i, s);
            }
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (tmpWav), kSR, 2, 16, {}, 0));
            w->writeFromAudioSampleBuffer (buf, 0, 22050);
        }
        soju::SojuProcessor p1, p2;
        p1.prepareToPlay (kSR, kBlk);
        const bool ok = p1.loadUserSample (tmpWav);
        check (ok && p1.hasCustomSample(), "loadUserSample loads temp WAV cleanly");
        juce::AudioBuffer<float> waitBlk (2, kBlk);
        for (int i = 0; i < 60 && p1.isLoading(); ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            juce::MidiBuffer m;
            p1.processBlock (waitBlk, m);
        }
        auto st = renderNotes (p1, { 60 }, 24);
        check (st.finite && st.rms > 0.01f, "Loaded user sample renders finite non-silent audio");

        juce::MemoryBlock mb;
        p1.getStateInformation (mb);
        p2.prepareToPlay (kSR, kBlk);
        p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p2.hasCustomSample() && p2.getCustomSamplePath() == tmpWav.getFullPathName(),
               "State round-trip restores custom user sample path");
        tmpWav.deleteFile();
    }

    // 16. Arp DAW transport lock
    std::printf ("16. Arp DAW transport lock\n");
    {
        soju::SojuProcessor p;
        TestHead head;
        head.bpm = 120.0;
        head.ppq = 0.0;
        p.setPlayHead (&head);
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (makeSinePatch (220.0, 44100));
        setParam (p, "mf_arp", 1.0f);
        setParam (p, "mf_amode", 0.0f); // Up
        setParam (p, "mf_arate", 3.0f); // 1/16 (0.25 ppq per step)

        juce::AudioBuffer<float> blk (2, kBlk);
        const double ppqPerBlock = (head.bpm / 60.0) * ((double) kBlk / kSR);
        int maxStep = 0;
        bool finite = true;
        float rmsAcc = 0.0f;
        for (int b = 0; b < 40; ++b)
        {
            head.ppq = (double) b * ppqPerBlock;
            juce::MidiBuffer m;
            if (b == 0)
            {
                m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                m.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 0);
                m.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100), 0);
            }
            p.processBlock (blk, m);
            maxStep = std::max (maxStep, p.getArpStep());
            for (int s = 0; s < kBlk; ++s)
            {
                const float l = blk.getSample (0, s), r = blk.getSample (1, s);
                if (! std::isfinite (l) || ! std::isfinite (r)) finite = false;
                rmsAcc += 0.25f * (l + r) * (l + r);
            }
        }
        const float rms = std::sqrt (rmsAcc / (float) (40 * kBlk));
        check (finite && rms > 0.01f && maxStep >= 1, "Arp DAW transport lock advances steps and renders cleanly");
    }

    // 17. VoiceSvf HP formula fix (Q = 5.0: DC attenuated < -30 dB, passband near unity, resonant peak around cutoff)
    std::printf ("17. VoiceSvf HP response at high Q\n");
    {
        auto measureGainDb = [] (double freq, float cutoffHz, float q) -> float
        {
            soju::VoiceSvf svf;
            svf.reset();
            svf.setParams (kSR, cutoffHz, q);
            double sumSq = 0.0;
            const int total = 44100;
            const int skip = 12000;
            for (int i = 0; i < total; ++i)
            {
                float x = (freq <= 0.0) ? 0.5f : (0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * freq * (double) i / kSR));
                float r = x;
                svf.process (x, r, soju::FilterType::HP);
                if (i >= skip) sumSq += (double) x * x;
            }
            const double inRms = (freq <= 0.0) ? 0.5 : (0.5 / std::sqrt (2.0));
            const double outRms = std::sqrt (sumSq / (double) (total - skip));
            return (float) (20.0 * std::log10 (std::max (1e-6, outRms / inRms)));
        };
        const float dcDb   = measureGainDb (0.0,    1000.0f, 5.0f);
        const float cutDb  = measureGainDb (1000.0, 1000.0f, 5.0f);
        const float passDb = measureGainDb (8000.0, 1000.0f, 5.0f);
        char msg[160];
        std::snprintf (msg, sizeof (msg), "VoiceSvf HP Q=5 gains: DC=%.1fdB cut=%.1fdB pass=%.1fdB", dcDb, cutDb, passDb);
        check (dcDb < -30.0f && cutDb > 10.0f && std::abs (passDb) < 2.0f, msg);
    }

    // 18. Classic PingPong mid-block reversal & Granular Reverse wrapping
    std::printf ("18. Classic PingPong & Granular Reverse wrapping\n");
    {
        auto shortLoop = makeSinePatch (440.0, 600);
        soju::SojuProcessor pPP;
        pPP.prepareToPlay (kSR, kBlk);
        pPP.setActivePatchForTests (shortLoop);
        setParam (pPP, "mf_engine", 0.0f);
        setParam (pPP, "mf_playdir", 2.0f); // PingPong
        setParam (pPP, "space", 0.0f);
        auto stPP = renderNotes (pPP, { 60 }, 24);
        check (stPP.finite && stPP.rms > 0.05f && stPP.zeroCrossings > 100, "Classic PingPong reverses mid-block without stalling");

        soju::SojuProcessor pGR;
        pGR.prepareToPlay (kSR, kBlk);
        pGR.setActivePatchForTests (makeSinePatch (220.0, 4096));
        setParam (pGR, "mf_engine", 2.0f); // Scan Grains
        setParam (pGR, "mf_p1", 1.0f);     // near sample 0 so reverse grains wrap past 0
        setParam (pGR, "mf_p2", 80.0f);    // long grain
        setParam (pGR, "mf_playdir", 1.0f); // Reverse
        setParam (pGR, "space", 0.0f);
        auto stGR = renderNotes (pGR, { 60 }, 30);
        check (stGR.finite && stGR.rms > 0.01f && stGR.zeroCrossings > 40, "Granular Reverse wraps past sample 0 cleanly");
    }

    // 19. ADSR Decay + Sustain
    std::printf ("19. ADSR Decay & Sustain\n");
    {
        auto renderTailRms = [] (float susPct) -> float
        {
            soju::SojuProcessor p;
            p.prepareToPlay (kSR, kBlk);
            p.setActivePatchForTests (makeSinePatch (220.0, 44100));
            setParam (p, "attack", 0.0f);
            setParam (p, "decay", 5.0f);
            setParam (p, "sustain", susPct);
            setParam (p, "space", 0.0f);
            juce::AudioBuffer<float> blk (2, kBlk);
            double sumSq = 0.0;
            int cnt = 0;
            for (int b = 0; b < 35; ++b)
            {
                juce::MidiBuffer m;
                if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                p.processBlock (blk, m);
                if (b >= 20)
                    for (int s = 0; s < kBlk; ++s) { const float x = blk.getSample (0, s); sumSq += (double) x * x; ++cnt; }
            }
            return cnt > 0 ? (float) std::sqrt (sumSq / (double) cnt) : 0.0f;
        };
        const float rFull = renderTailRms (100.0f);
        const float rLow  = renderTailRms (20.0f);
        char msg[128];
        std::snprintf (msg, sizeof (msg), "ADSR decay+sustain reduces held level (20%%=%.3f vs 100%%=%.3f)", rLow, rFull);
        check (rFull > 0.1f && rLow < rFull * 0.45f, msg);
    }

    // 20. Per-voice POLY KEY/VEL -> CUTOFF & Filter Key Tracking
    std::printf ("20. Per-voice POLY modulation & Filter Key Tracking\n");
    {
        auto renderNote = [] (int note, int vel, float tonePct, float resPct, float keyTrk, float kvToCut) -> Stats
        {
            soju::SojuProcessor p;
            p.prepareToPlay (kSR, kBlk);
            p.setActivePatchForTests (makeSinePatch (220.0, 44100));
            setParam (p, "mf_polyfilt", 1.0f);
            setParam (p, "tone", tonePct);
            setParam (p, "mf_ftype", 0.0f);
            setParam (p, "mf_res", resPct);
            setParam (p, "mf_keytrk", keyTrk);
            setParam (p, "mod_4_4", kvToCut); // KEY/VEL -> CUTOFF
            setParam (p, "space", 0.0f);
            juce::AudioBuffer<float> blk (2, kBlk);
            Stats st;
            double sumSq = 0.0; int total = 0; float prev = 0.0f;
            for (int b = 0; b < 20; ++b)
            {
                juce::MidiBuffer m;
                if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) vel), 0);
                p.processBlock (blk, m);
                for (int s = 0; s < kBlk; ++s)
                {
                    const float l = blk.getSample (0, s), r = blk.getSample (1, s);
                    if (! std::isfinite (l) || ! std::isfinite (r)) st.finite = false;
                    const float mv = 0.5f * (l + r);
                    sumSq += (double) mv * mv;
                    if ((prev <= 0.0f && mv > 0.0f) || (prev >= 0.0f && mv < 0.0f)) ++st.zeroCrossings;
                    prev = mv;
                    ++total;
                }
            }
            st.rms = total > 0 ? (float) std::sqrt (sumSq / (double) total) : 0.0f;
            return st;
        };
        // With flat Q (res=0) and base cutoff ~460 Hz on note 72 (fund 440, 2nd 880 Hz), 100% key-track shifts cutoff to ~920 Hz.
        const auto sHiNoTrk = renderNote (72, 90, 25.0f, 0.0f, 0.0f, 0.0f);
        const auto sHiTrk   = renderNote (72, 90, 25.0f, 0.0f, 100.0f, 0.0f);
        const auto sSoft = renderNote (60, 30, 35.0f, 20.0f, 0.0f, 90.0f);
        const auto sLoud = renderNote (60, 120, 35.0f, 20.0f, 0.0f, 90.0f);
        char ktMsg[128];
        std::snprintf (ktMsg, sizeof (ktMsg), "Filter key-track opens high note brighter (100%%=%.3f vs 0%%=%.3f)", sHiTrk.rms, sHiNoTrk.rms);
        check (sHiNoTrk.finite && sHiTrk.finite && sHiTrk.rms > sHiNoTrk.rms * 1.15f, ktMsg);
        check (sSoft.finite && sLoud.finite && sLoud.rms > sSoft.rms * 1.4f, "Per-voice KEY/VEL->CUTOFF opens louder notes brighter");
    }

    // 21. MIDI CC74 (Cutoff), CC71 (Resonance), and Bend Range (+/-12 st)
    std::printf ("21. MIDI CC74, CC71, and Pitch Bend Range\n");
    {
        auto renderWithCc = [] (int ccNum, int ccVal, int bendWheel, int bendRangeIdx) -> Stats
        {
            soju::SojuProcessor p;
            p.prepareToPlay (kSR, kBlk);
            p.setActivePatchForTests (makeSinePatch (220.0, 44100));
            setParam (p, "tone", 38.0f); // ~880 Hz — sits right on the 4th harmonic so CC74 and CC71 act clearly
            setParam (p, "mf_res", 15.0f);
            setParam (p, "mf_bend", (float) bendRangeIdx);
            setParam (p, "space", 0.0f);
            juce::AudioBuffer<float> blk (2, kBlk);
            Stats st;
            double sumSq = 0.0; int total = 0; float prev = 0.0f;
            for (int b = 0; b < 30; ++b)
            {
                juce::MidiBuffer m;
                if (b == 0)
                {
                    if (ccNum >= 0) m.addEvent (juce::MidiMessage::controllerEvent (1, ccNum, ccVal), 0);
                    if (bendWheel >= 0) m.addEvent (juce::MidiMessage::pitchWheel (1, bendWheel), 0);
                    m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                }
                p.processBlock (blk, m);
                if (b >= 4) // measure after CC smoothing settles
                {
                    for (int s = 0; s < kBlk; ++s)
                    {
                        const float l = blk.getSample (0, s), r = blk.getSample (1, s);
                        if (! std::isfinite (l) || ! std::isfinite (r)) st.finite = false;
                        const float mv = 0.5f * (l + r);
                        sumSq += (double) mv * mv;
                        if ((prev <= 0.0f && mv > 0.0f) || (prev >= 0.0f && mv < 0.0f)) ++st.zeroCrossings;
                        prev = mv;
                        ++total;
                    }
                }
            }
            st.rms = total > 0 ? (float) std::sqrt (sumSq / (double) total) : 0.0f;
            return st;
        };
        const auto sBase  = renderWithCc (-1, 0, -1, 0);
        const auto sCc74  = renderWithCc (74, 0, -1, 0);
        const auto sCc71  = renderWithCc (71, 120, -1, 0);
        const auto sBend2 = renderWithCc (-1, 0, 16383, 0);
        const auto sBend12= renderWithCc (-1, 0, 16383, 2);
        char c74Msg[128], c71Msg[128];
        std::snprintf (c74Msg, sizeof (c74Msg), "MIDI CC74 darkens cutoff measurably (%.3f vs %.3f)", sCc74.rms, sBase.rms);
        std::snprintf (c71Msg, sizeof (c71Msg), "MIDI CC71 boosts resonance measurably (%.3f vs %.3f)", sCc71.rms, sBase.rms);
        check (sCc74.finite && sCc74.rms < sBase.rms * 0.7f, c74Msg);
        check (sCc71.finite && std::abs (sCc71.rms - sBase.rms) > 0.01f, c71Msg);
        check (sBend12.finite && sBend12.zeroCrossings > sBend2.zeroCrossings + 40, "Pitch bend +/-12 st shifts pitch much further than +/-2 st");
    }

    // 22. Pitch root-note detection, customRoot persistence, and zero-dropout A/B compare
    std::printf ("22. Root detection, customRoot persistence, and zero-dropout A/B\n");
    {
        juce::AudioBuffer<float> a4 (1, 16384);
        for (int i = 0; i < 16384; ++i)
            a4.setSample (0, i, (float) (0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * 440.0 * (double) i / kSR)));
        const int det = soju::detectSampleRootNote (a4, kSR);
        char msg[96];
        std::snprintf (msg, sizeof (msg), "detectSampleRootNote detects 440 Hz as A4 (got MIDI %d)", det);
        check (std::abs (det - 69) <= 1, msg);

        auto tmpWav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("soju_root_persist_test.wav");
        tmpWav.deleteFile();
        {
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (tmpWav), kSR, 1, 16, {}, 0));
            w->writeFromAudioSampleBuffer (a4, 0, 16384);
        }
        soju::SojuProcessor p1, p2;
        p1.prepareToPlay (kSR, kBlk);
        p1.loadUserSample (tmpWav, 67);
        juce::AudioBuffer<float> waitBlk (2, kBlk);
        for (int i = 0; i < 60 && p1.isLoading(); ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            juce::MidiBuffer m;
            p1.processBlock (waitBlk, m);
        }
        check (p1.getUserSampleRoot() == 67, "loadUserSample preserves forced custom root");
        setParam (p1, "tone", 80.0f);
        p1.switchAbSlot (1);
        setParam (p1, "tone", 30.0f);
        p1.switchAbSlot (0);
        check (! p1.isLoading() && std::abs (getParamRaw (p1, "tone") - 80.0f) < 0.2f,
               "switchAbSlot swaps params without reloading sample");

        juce::MemoryBlock mb;
        p1.getStateInformation (mb);
        p2.prepareToPlay (kSR, kBlk);
        p2.setStateInformation (mb.getData(), (int) mb.getSize());
        for (int i = 0; i < 60 && p2.isLoading(); ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            juce::MidiBuffer m;
            p2.processBlock (waitBlk, m);
        }
        check (p2.getUserSampleRoot() == 67, "State round-trip restores customRoot");
        tmpWav.deleteFile();
    }

    // Simulate damaged Akai sectors in one channel and then in both.
    {
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getNonexistentChildFile ("soju_pad_test", "", false);
        dir.createDirectory();
        juce::AudioFormatManager fm;
        fm.registerBasicFormats();
        for (int damagedChannels : { 1, 2 })
        {
            juce::AudioBuffer<float> audio (2, 65536);
            for (int i = 0; i < audio.getNumSamples(); ++i)
            {
                const float tone = 0.2f * std::sin (0.03f * (float) i);
                const float step = ((i + 96) / 4096) % 2 ? 0.4f : -0.4f;
                audio.setSample (0, i, tone + step);
                audio.setSample (1, i, tone + (damagedChannels == 2 ? step : 0.0f));
            }
            juce::WavAudioFormat format;
            auto file = dir.getChildFile (damagedChannels == 1 ? "one.wav" : "both.wav");
            std::unique_ptr<juce::AudioFormatWriter> writer (format.createWriterFor (
                new juce::FileOutputStream (file), kSR, 2, 16, {}, 0));
            writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
        }
        dir.getChildFile ("pack.json").replaceWithText (
            R"({"name":"Meltdown","patches":[{"name":"Pop Pad","category":"Pads","zones":[)"
            R"({"file":"one.wav","root":60,"lo":60,"hi":64},{"file":"both.wav","root":55,"lo":55,"hi":59}]}]})");
        auto pack = soju::Pack::open (dir);
        auto patch = pack ? pack->loadPatch (0, fm) : nullptr;
        const bool loaded = patch && patch->zones.size() == 2;
        check (loaded && patch->zones[0].data.getMagnitude (0, 0, 32000) < 0.21f
                      && patch->zones[0].data.getMagnitude (0, 0, 32000) > 0.18f,
               "Meltdown recovers one damaged channel from the good channel");
        check (loaded && patch->zones[1].root == 60 && patch->zones[1].lo == 55 && patch->zones[1].hi == 59
                      && patch->zones[1].data.getMagnitude (1, 0, 32000) < 0.21f,
               "Damaged stereo zone uses its neighbour's pitch and keeps its own keys");
        dir.deleteRecursively();
    }

    // A deliberately non-periodic cut through a sustained tone exposes a
    // repeated loop head, a silent edge, or lost fractional wrap position.
    for (int direction : { 0, 1 })
    {
        soju::SojuProcessor p;
        p.prepareToPlay (48000.0, kBlk);
        auto patch = makeSinePatch (220.0, 6000);
        auto& data = patch->zones.front().data;
        for (int i = 0; i < data.getNumSamples(); ++i)
        {
            const float x = 0.35f * std::sin (0.021f * (float) i);
            data.setSample (0, i, x);
            data.setSample (1, i, x);
        }
        p.setActivePatchForTests (patch);
        setParam (p, "mf_engine", 1);
        setParam (p, "mf_playdir", (float) direction);
        setParam (p, "mf_p1", 34);
        setParam (p, "mf_p2", 62);
        setParam (p, "mf_p3", 80);
        setParam (p, "attack", 0);
        setParam (p, "motion", 0);
        setParam (p, "space", 0);
        setParam (p, "echo", 0);
        juce::AudioBuffer<float> block (2, kBlk);
        float prev = 0, maxStep = 0, minimum = 1;
        for (int b = 0; b < 180; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 110), 0);
            p.processBlock (block, midi);
            for (int i = 0; i < kBlk; ++i)
            {
                const float x = block.getSample (0, i);
                if (b > 30)
                    maxStep = std::max (maxStep, std::abs (x - prev));
                prev = x;
            }
            if (b > 30) minimum = std::min (minimum, block.getRMSLevel (0, 0, kBlk));
        }
        check (maxStep < 0.015f && minimum > 0.03f, direction == 0
            ? "Forward sample loops sustain without clicks or dips"
            : "Reverse sample loops sustain without clicks or dips");
    }

    // Force the output stage above full scale with a loud stereo chord.
    {
        soju::SojuProcessor p;
        p.prepareToPlay (kSR, kBlk);
        auto patch = makeSinePatch();
        patch->gain = 3.0f;
        patch->zones.front().data.applyGain (1, 0, 44100, 0.25f);
        p.setActivePatchForTests (patch);
        setParam (p, "motion", 0.0f);
        setParam (p, "echo", 0.0f);
        setParam (p, "space", 0.0f);
        juce::AudioBuffer<float> block (2, kBlk);
        float peak = 0.0f, balanceError = 0.0f;
        for (int b = 0; b < 75; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                for (int note = 48; note < 72; note += 2)
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 127), 0);
            p.processBlock (block, midi);
            for (int i = 0; i < kBlk; ++i)
            {
                const float l = block.getSample (0, i), r = block.getSample (1, i);
                peak = std::max (peak, std::abs (l));
                if (b >= 20) balanceError = std::max (balanceError, std::abs (r - l * 0.25f));
            }
        }
        check (peak > 0.79f && peak < 0.80001f, "Dense chord retains headroom after master gain");
        check (balanceError < 0.0001f, "Output limiter preserves stereo balance");
    }


    // ---- Tempo sync ----
    std::printf ("Tempo sync\n");
    static constexpr double kRatios[] = { 0.5, 0.75, 0.9, 1.1, 1.5, 2.0 };

    // Host tempo equal to the loop's own tempo must be a no-op.
    for (bool sliced : { true, false })
    {
        const auto ref = renderLoop (makeTempoLoop (LoopKind::Tone, sliced), 0.0, 5.0);
        const auto out = renderLoop (makeTempoLoop (LoopKind::Tone, sliced), 120.0, 5.0);
        double err = 0, sig = 0;
        for (size_t i = 4410; i < ref.size(); ++i) { const double d = out[i] - ref[i]; err += d * d; sig += (double) ref[i] * ref[i]; }
        const double db = 10.0 * std::log10 ((err + 1e-20) / (sig + 1e-20));
        std::printf ("    unity residual (%s): %.1f dB\n", sliced ? "sliced" : "unsliced", db);
        check (db < -60.0, sliced ? "Sliced loop at its own tempo nulls against the unsynced loop"
                                  : "Unsliced loop at its own tempo nulls against the unsynced loop");
    }

    // A steady tone must come out without clicks (both paths) and without level flutter (unsliced path).
    for (bool sliced : { true, false })
    {
        const auto ref = renderLoop (makeTempoLoop (LoopKind::Tone, sliced), 0.0, 4.0);
        const float refStep = maxStepOf (ref, 8820, 160000), refRms = rmsOf (ref, 8820, 160000);
        float worstStep = 0, lo = 10, hi = 0;
        for (double q : kRatios)
        {
            const auto out = renderLoop (makeTempoLoop (LoopKind::Tone, sliced), 120.0 * q, 4.0);
            worstStep = std::max (worstStep, maxStepOf (out, 8820, 160000) / refStep);
            for (int a = 8820; a + 802 < 160000; a += 401)
            {
                const float r = rmsOf (out, a, a + 802) / refRms;
                lo = std::min (lo, r); hi = std::max (hi, r);
            }
        }
        std::printf ("    tone (%s): worst step x%.2f, level %.2f..%.2f\n", sliced ? "sliced" : "unsliced", worstStep, lo, hi);
        check (worstStep < 2.5f, sliced ? "Sliced tone stretches without clicks" : "Unsliced tone stretches without clicks");
        if (! sliced)
            check (lo > 0.891f && hi < 1.122f, "Unsliced tone holds its level within 1 dB at 0.5x to 2x");
    }

    // The host tempo moving away from the loop's own tempo mid-note must not click.
    for (bool sliced : { true, false })
    {
        const auto ref = renderLoop (makeTempoLoop (LoopKind::Tone, sliced), 0.0, 3.0);
        const auto out = renderLoop (makeTempoLoop (LoopKind::Tone, sliced), 120.0, 3.0, -1.0, 104.0);
        const float ratio = maxStepOf (out, 8820, 130000) / maxStepOf (ref, 8820, 130000);
        check (ratio < 2.5f && rmsOf (out, 88200, 130000) > 0.5f * rmsOf (ref, 88200, 130000),
               sliced ? "Sliced loop follows a tempo change mid-note without clicks"
                      : "Unsliced loop follows a tempo change mid-note without clicks");
    }

    // Every hit of a sliced 16th-note loop lands within 1 ms of the host grid.
    {
        double worstMs = 0; bool counts = true;
        for (double q : kRatios)
        {
            const auto out = renderLoop (makeTempoLoop (LoopKind::Clicks, true), 120.0 * q, 4.0);
            const auto hits = hitsOf (out);
            const double grid = 5512.5 / q;
            const int expected = (int) ((out.size() - 2205) / grid) + 1;
            if (std::abs ((int) hits.size() - expected) > 1) counts = false;
            for (int h : hits)
            {
                const double k = std::round (h / grid);
                worstMs = std::max (worstMs, std::abs (h - k * grid) / kSR * 1000.0);
            }
        }
        std::printf ("    click timing: worst %.2f ms\n", worstMs);
        check (counts && worstMs < 1.0, "Sliced hits stay within 1 ms of the host grid at 0.5x to 2x");
    }

    // An unsliced synced loop starts at full level.
    {
        const auto ref = renderLoop (makeTempoLoop (LoopKind::Tone, false), 0.0, 0.5);
        const auto out = renderLoop (makeTempoLoop (LoopKind::Tone, false), 96.0, 0.5);
        const float d = 20.0f * std::log10 ((rmsOf (out, kBlk, kBlk + 220) + 1e-9f) / (rmsOf (ref, kBlk, kBlk + 220) + 1e-9f));
        std::printf ("    first 5 ms: %+.1f dB\n", d);
        check (std::abs (d) < 1.0f, "Unsliced synced loop starts at full level");
    }

    // The loop keeps to the bar line over 16 bars.
    for (bool sliced : { true, false })
    {
        const double host = 97.0, bar = 4.0 * 60.0 / host * kSR;
        const auto out = renderLoop (makeTempoLoop (LoopKind::BarClick, sliced), host, 16.5 * 4.0 * 60.0 / host);
        const auto hits = hitsOf (out);
        double worstMs = 0;
        for (size_t i = 0; i < hits.size(); ++i)
            worstMs = std::max (worstMs, std::abs (hits[i] - (double) i * bar) / kSR * 1000.0);
        std::printf ("    bar line (%s): %d bars, worst %.2f ms\n", sliced ? "sliced" : "unsliced", (int) hits.size(), worstMs);
        check (hits.size() == 17 && worstMs < (sliced ? 1.0 : 12.0),
               sliced ? "Sliced loop stays within 1 ms of the bar line over 16 bars"
                      : "Unsliced loop stays within 12 ms of the bar line over 16 bars");
    }

    // A looped zone in a one-shot patch stops when the key is released.
    for (double host : { 0.0, 100.0 })
    {
        const auto out = renderLoop (makeTempoLoop (LoopKind::Tone, true, true), host, 3.0, 1.0);
        check (rmsOf (out, 44100 * 2, 44100 * 3) < 1e-4f,
               host > 0 ? "Synced looped zone in a one-shot patch stops on note-off"
                        : "Looped zone in a one-shot patch stops on note-off");
    }

    std::printf ("\nResult: %d passed, %d failed\n", gPasses, gFails);
    return gFails == 0 ? 0 : 1;
}
