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
            const float s = 0.45f * std::sin (2.0 * juce::MathConstants<double>::pi * f * (double) i / kSR)
                          + 0.20f * std::sin (4.0 * juce::MathConstants<double>::pi * f * (double) i / kSR)
                          + 0.12f * std::sin (8.0 * juce::MathConstants<double>::pi * f * (double) i / kSR);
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
            for (int i = 0; i < 1024; ++i) buf.setSample (0, i, 0.5f * std::sin (0.1f * i));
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
        p.setActivePatchForTests (single);
        auto stSingle = renderNotes (p, { 60 }, 20);
        p.prepareToPlay (kSR, kBlk);
        p.setActivePatchForTests (dual);
        auto stDual = renderNotes (p, { 60 }, 20);
        check (stSingle.finite && stSingle.rms > 0.05f, "Classic single-layer produces audio");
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
                const float s = 0.4f * std::sin (2.0 * juce::MathConstants<double>::pi * 330.0 * (double) i / kSR);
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

    std::printf ("\nResult: %d passed, %d failed\n", gPasses, gFails);
    return gFails == 0 ? 0 : 1;
}
