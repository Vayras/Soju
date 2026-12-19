#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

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
    l.add (pct ("tone", "Tone", 100), pct ("attack", "Attack", 0), pct ("release", "Release", 30),
           pct ("motion", "Motion", 0), pct ("echo", "Echo", 0), pct ("space", "Space", 20));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                        juce::NormalisableRange<float> (-24.0f, 6.0f, 0.01f), 0.0f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "sync", 1 }, "Tempo Sync", true));
    return l;
}

SojuProcessor::SojuProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "soju", layout())
{
    formats.registerBasicFormats();
    pTone = params.getRawParameterValue ("tone");
    pAttack = params.getRawParameterValue ("attack");
    pRelease = params.getRawParameterValue ("release");
    pMotion = params.getRawParameterValue ("motion");
    pEcho = params.getRawParameterValue ("echo");
    pSpace = params.getRawParameterValue ("space");
    pVolume = params.getRawParameterValue ("volume");
    pSync = params.getRawParameterValue ("sync");
    rescanPacks();
    if (! packs.empty())
        selectPack (0, 0, true);
    startTimerHz (30);
}

SojuProcessor::~SojuProcessor()
{
    stopTimer();
    loader.removeAllJobs (true, 4000);
}

bool SojuProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SojuProcessor::rescanPacks()
{
    auto root = defaultPacksFolder();
    root.createDirectory();
    packs = findPacks (root);
}

juce::String SojuProcessor::currentPatchName() const
{
    if (pack && patchIndex >= 0 && patchIndex < (int) pack->patches.size())
        return pack->patches[(size_t) patchIndex].name;
    return {};
}

void SojuProcessor::selectPack (int idx, int patch, bool applyDefaults)
{
    if (idx < 0 || idx >= (int) packs.size())
        return;
    if (auto p = Pack::open (packs[(size_t) idx]))
    {
        pack = std::move (p);
        selectPatch (juce::jlimit (0, juce::jmax (0, (int) pack->patches.size() - 1), patch), applyDefaults);
    }
}

void SojuProcessor::selectPatch (int index, bool applyDefaults)
{
    if (! pack || pack->patches.empty())
        return;
    patchIndex = juce::jlimit (0, (int) pack->patches.size() - 1, index);
    loading = true;
    applyDefaultsOnLoad = applyDefaults;
    auto packRef = pack;
    const int i = patchIndex;
    loader.removeAllJobs (false, 0);
    loader.addJob ([this, packRef, i]
    {
        auto p = packRef->loadPatch (i, formats);
        {
            const juce::SpinLock::ScopedLockType sl (swapLock);
            pending = std::move (p);
        }
        hasPending = true;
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
    // free retired patch data off the audio thread
    {
        const juce::SpinLock::ScopedLockType sl (swapLock);
        retired.reset();
    }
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
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) block, 2 };
    hp.prepare (spec); hp.setType (juce::dsp::StateVariableTPTFilterType::highpass); hp.setCutoffFrequency (25.0f);
    lp.prepare (spec); lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass); lp.setResonance (0.707f);
    chorus.prepare (spec); chorus.setRate (0.32f); chorus.setDepth (0.28f); chorus.setCentreDelay (7.0f); chorus.setFeedback (0.0f);
    reverb.prepare (spec);
    delayBuf.setSize (2, (int) (sampleRate * 2.5) + 1);
    delayBuf.clear();
    delayWrite = 0;
    fbState[0] = fbState[1] = 0;
    wetBuf.setSize (2, block);
    cutoff.reset (sampleRate, 0.03); cutoff.setCurrentAndTargetValue (toneHz (*pTone));
    echoWet.reset (sampleRate, 0.05); chorusMix.reset (sampleRate, 0.05);
    for (auto& v : voices) { v.env.setSampleRate (sampleRate); v.zone = nullptr; }
}

void SojuProcessor::startVoice (int note, int vel, int sampleOffset)
{
    if (! active)
        return;
    const Zone* zs[8];
    const int nz = active->findZones (note, vel, zs);
    const float vt = active->velocity;
    const float vg = (1.0f - vt) + vt * std::pow (vel / 127.0f, 1.6f);
    for (int k = 0; k < nz; ++k)
    {
        const Zone* z = zs[k];
        if (z->group > 0) // choke: fade out whatever else is sounding in this group
            for (auto& c : voices)
                if (c.active() && c.zone->group == z->group && c.stealStep == 0.0f)
                    c.stealStep = 1.0f / (float) (0.005 * sr);
        // pick a free voice, else steal the oldest
        Voice* v = nullptr;
        for (auto& c : voices) if (! c.active()) { v = &c; break; }
        if (v == nullptr)
        {
            v = &voices[0];
            for (auto& c : voices) if (c.age < v->age) v = &c;
        }
        v->zone = z;
        v->note = note;
        v->xpose = active->mapShift[note & 127];
        v->pos = 0;
        v->gain = vg * z->gain * active->gain;
        v->panL = z->pan > 0 ? 1.0f - z->pan : 1.0f;
        v->panR = z->pan < 0 ? 1.0f + z->pan : 1.0f;
        v->held = true; v->sustained = false;
        v->age = ++ageCounter;
        v->stealFade = 1.0f; v->stealStep = 0.0f;
        // a loop always starts from its top when the key goes down (and then runs at the host tempo)
        v->vt = 0; v->slice = -1; v->xf = 0; v->gate = 1; v->gon[0] = v->gon[1] = false; v->gcount = 0; v->gnext = 0;
        v->tail = false; v->tfade = 0; v->glim[0] = v->glim[1] = 1e300;
        // Far above (or below) its recorded note a sample races (or crawls) through its sustain loop, and a long loop then repeats several
        // times a second - it sounds like a stuttering loop, not a held note. There, keep the sample's own timing
        // (grains read at the note's pitch) so the loop cycles at its natural rate. Short waveform loops are left alone.
        {
            const bool looped = z->loopEnd > z->loopStart && z->loopStart >= 0;
            const double loopSec = looped ? (z->loopEnd - z->loopStart + 1) / z->sampleRate : 0.0;
            const double up = (double) (note - z->root) + z->tune;
            juce::ignoreUnused (sampleOffset);
            v->keep = ! z->fixed && looped && loopSec >= 0.15 && up > 9.0 && ! (z->bpm > 0 && z->beats > 0);
            if (v->keep)
            {   // start at full level: one grain already at its peak, its partner rising, so the attack is not softened
                const int G = juce::jmax (256, (int) (0.08 * sr)), H = G / 2;
                v->gpos[0] = v->gpos[1] = 0.0; v->gage[0] = H; v->gage[1] = 0;
                v->gon[0] = v->gon[1] = true; v->gcount = H; v->gnext = 0;
            }
        }
        juce::ADSR::Parameters ap;
        ap.attack = attackSec (*pAttack);
        ap.decay = 1.0f; ap.sustain = 1.0f;
        ap.release = releaseSec (*pRelease);
        v->env.setParameters (ap);
        v->env.reset();
        v->env.noteOn();
    }
}

void SojuProcessor::stopNote (int note)
{
    const bool oneshot = active != nullptr && active->oneshot;
    for (auto& v : voices)
        if (v.active() && v.note == note && v.held)
        {
            if (oneshot) { v.held = false; continue; } // plays to the end of its sample
            v.held = false;
            if (sustainPedal) v.sustained = true;
            else v.env.noteOff();
        }
}

static inline float hermite (float xm1, float x0, float x1, float x2, float t)
{
    const float c = (x1 - xm1) * 0.5f;
    const float v = x0 - x1;
    const float w = c + v;
    const float a = w + v + (x2 - x0) * 0.5f;
    const float b = w + a;
    return ((((a * t) - b) * t + c) * t + x0);
}

void SojuProcessor::renderVoices (juce::AudioBuffer<float>& out, int start, int num)
{
    auto* L = out.getWritePointer (0, start);
    auto* R = out.getWritePointer (1, start);
    const float relS = releaseSec (*pRelease);
    const bool sync = syncOn() && hostKnown;
    const float host = hostBpm.load();
    for (auto& v : voices)
    {
        if (! v.active()) continue;
        const Zone& z = *v.zone;
        const int len = z.data.getNumSamples();
        const bool loop = z.loopEnd > z.loopStart && z.loopStart >= 0;
        const int ls = z.loopStart, le = z.loopEnd, ll = le - ls + 1;
        const float* c0 = z.data.getReadPointer (0);
        const float* c1 = z.data.getReadPointer (z.data.getNumChannels() > 1 ? 1 : 0);
        v.inc = std::pow (2.0, ((z.fixed ? 0 : v.note - z.root) + v.xpose + z.tune + bend) / 12.0) * z.sampleRate / sr;
        if (! v.held && ! v.sustained) { auto p = v.env.getParameters(); if (p.release != relS) { p.release = relS; v.env.setParameters (p); } }
        auto at = [&] (const float* d, int i) -> float
        {
            if (i < 0) return 0.0f;
            if (loop && i > le) i = ls + (i - ls) % ll;
            return i < len ? d[i] : 0.0f;
        };
        auto read = [&] (double p, float& l, float& r)
        {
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
        };

        const bool synced = sync && z.bpm > 0 && z.beats > 0 && host > 20.0f;
        const bool stretch = synced || v.keep;
        if (! stretch)
        {
            for (int s = 0; s < num; ++s)
            {
                const float e = v.env.getNextSample() * v.gain * v.stealFade;
                float l, r;
                read (v.pos, l, r);
                L[s] += l * e * v.panL;
                R[s] += r * e * v.panR;
                v.pos += v.inc;
                if (v.stealStep > 0.0f)
                {
                    v.stealFade -= v.stealStep;
                    if (v.stealFade <= 0.0f) { v.zone = nullptr; break; }
                }
                if (loop) { while (v.pos > le + 1) v.pos -= ll; }
                else if (v.pos >= len) { v.zone = nullptr; break; }
                if (! v.env.isActive()) { v.zone = nullptr; break; }
            }
            continue;
        }

        // ---- tempo-synced playback: the recording's timeline (vt) runs at host/original tempo, while the sound
        // itself plays at its own pitch. Sliced zones re-trigger each hit on time (drums keep their attack);
        // the rest use two overlapping 60 ms grains.
        const double tempoInc = synced ? (double) host / z.bpm * z.sampleRate / sr : z.sampleRate / sr;
        const double end = loop ? (double) le + 1 : (double) len;
        const double wrapTo = loop ? (double) ls : -1.0;
        const int ns = synced ? (int) z.slices.size() : 0;
        const int xfN = juce::jmax (16, (int) (0.003 * sr));
        const int G = juce::jmax (256, (int) ((synced ? 0.06 : 0.08) * sr)), H = G / 2;
        const double fadeSrc = 0.004 * z.sampleRate;
        const int HS = juce::jmax (128, (int) (0.025 * sr));     // slice tails: 50 ms grains
        // WSOLA: start a new grain where the waveform lines up with the grain it takes over from, so the two add up
        // without phase cancellation (no flutter at the grain rate)
        auto align = [&] (double target, int other) -> double
        {
            if (! v.gon[other]) return target;
            const double pOld = v.gpos[other];
            const int D = juce::jmax (8, (int) (0.010 * z.sampleRate));
            const int W = 64;
            const double step = juce::jmax (1.0, v.inc);
            float ref[W]; double rr = 0;
            for (int j = 0; j < W; ++j) { ref[j] = at (c0, (int) (pOld + j * step)); rr += ref[j] * ref[j]; }
            if (rr <= 1e-9) return target;
            auto score = [&] (int d) -> double
            {
                const double p0 = target + d;
                if (p0 < 0) return -2.0;
                double xy = 0, yy = 0;
                for (int j = 0; j < W; ++j) { const float y = at (c0, (int) (p0 + j * step)); xy += ref[j] * y; yy += y * y; }
                return xy / std::sqrt (rr * yy + 1e-12);
            };
            double best = -2.0; int bestD = 0;
            for (int d = -D; d <= D; d += 4) { const double c = score (d); if (c > best) { best = c; bestD = d; } }
            const int cd = bestD;
            for (int d = cd - 3; d <= cd + 3; ++d) { const double c = score (d); if (c > best) { best = c; bestD = d; } }
            return juce::jmax (0.0, target + bestD);
        };
        bool ended = false;
        for (int s = 0; s < num && ! ended; ++s)
        {
            const float e = v.env.getNextSample() * v.gain * v.stealFade;
            float l = 0, r = 0;
            if (ns > 0)
            {
                int k = (v.slice >= 0 && v.slice < ns && z.slices[(size_t) v.slice] <= v.vt) ? v.slice : -1;
                if (v.slice == -3) k = -1;
                while (k + 1 < ns && z.slices[(size_t) k + 1] <= v.vt) ++k;
                if (k < 0) k = 0;
                if (k != v.slice)
                {
                    if ((v.slice >= 0 || v.slice == -3) && ! v.tail) { v.prevPos = v.pos; v.xf = 1.0f; }
                    v.slice = k;
                    v.pos = (double) z.slices[(size_t) k];
                    v.gate = 1.0f; v.tail = false; v.tfade = 0;
                }
                const double sStart = (double) z.slices[(size_t) k];
                const double nextStart = k + 1 < ns ? (double) z.slices[(size_t) k + 1] : end;
                const double Lk = nextStart - sStart;
                // q: how much of the timeline passes per frame of sound. Below 1 (slower tempo, or pitched up) a hit
                // runs out before the next one is due: play its attack as recorded, then stretch its tail to fit.
                const double q = tempoInc / v.inc;
                const bool hybrid = q < 0.97 && Lk > 0.03 * z.sampleRate;
                const double Tw = juce::jmin (0.045 * z.sampleRate, 0.5 * Lk);
                float dg = 1.0f;
                if (hybrid && ! v.tail && v.pos - sStart >= Tw) { v.tail = true; v.tfade = 0; v.gcount = 0; }
                if (hybrid && v.tail)
                {
                    dg = v.tfade < HS ? 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * (float) v.tfade / (float) HS) : 0.0f;
                    ++v.tfade;
                }
                if (dg > 0.0f)
                {
                    read (v.pos, l, r);
                    if (! hybrid && v.pos > nextStart - fadeSrc) v.gate = (float) juce::jmax (0.0, (nextStart - v.pos) / fadeSrc);
                    if (hybrid && v.pos > nextStart - fadeSrc) dg *= (float) juce::jmax (0.0, (nextStart - v.pos) / fadeSrc);
                    l *= v.gate * dg; r *= v.gate * dg;
                    v.pos += v.inc;
                }
                if (v.xf > 0.0f)
                {
                    float pl, pr;
                    read (v.prevPos, pl, pr);
                    l = l * (1.0f - v.xf) + pl * v.xf;
                    r = r * (1.0f - v.xf) + pr * v.xf;
                    v.prevPos += v.inc;
                    v.xf -= 1.0f / (float) xfN;
                }
                if (hybrid && v.tail)
                {
                    if (v.gcount <= 0)
                    {
                        const double u = v.vt - sStart;
                        double src = Tw + (u - Tw * q) * (Lk - Tw) / juce::jmax (1.0, Lk - Tw * q);
                        src = juce::jlimit (Tw, Lk, src);
                        const double startAt = v.tfade <= 1 ? v.pos : align (sStart + src, v.gnext ^ 1);
                        v.gpos[v.gnext] = startAt; v.gage[v.gnext] = 0; v.gon[v.gnext] = true; v.glim[v.gnext] = nextStart;
                        v.gnext ^= 1; v.gcount = HS;
                    }
                    --v.gcount;
                }
                for (int g = 0; g < 2; ++g)      // tail grains (also those still ringing from the hit before)
                {
                    if (! v.gon[g]) continue;
                    const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) v.gage[g] / (float) (2 * HS));
                    const float lim = (float) juce::jlimit (0.0, 1.0, (v.glim[g] - v.gpos[g]) / fadeSrc);
                    float gl, gr;
                    read (v.gpos[g], gl, gr);
                    l += gl * w * lim; r += gr * w * lim;
                    v.gpos[g] += v.inc;
                    if (++v.gage[g] >= 2 * HS || lim <= 0.0f) v.gon[g] = false;
                }
            }
            else
            {
                if (v.gcount <= 0)
                {
                    const double start = align (v.vt, v.gnext ^ 1);
                    v.gpos[v.gnext] = start; v.gage[v.gnext] = 0; v.gon[v.gnext] = true;
                    v.gnext ^= 1; v.gcount = H;
                }
                --v.gcount;
                for (int g = 0; g < 2; ++g)
                {
                    if (! v.gon[g]) continue;
                    const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) v.gage[g] / (float) G);
                    float gl, gr;
                    double gp = v.gpos[g];
                    if (wrapTo >= 0) { while (gp >= end) gp -= end - wrapTo; }
                    read (gp, gl, gr);
                    l += gl * w; r += gr * w;
                    v.gpos[g] += v.inc;
                    if (++v.gage[g] >= G) v.gon[g] = false;
                }
            }
            L[s] += l * e * v.panL;
            R[s] += r * e * v.panR;
            v.vt += tempoInc;
            if (v.vt >= end)
            {
                if (wrapTo >= 0) { v.vt = wrapTo + std::fmod (v.vt - end, end - wrapTo); v.slice = -3; }
                else ended = true;   // one-shot: let the last slice / grains finish below
            }
            if (v.stealStep > 0.0f)
            {
                v.stealFade -= v.stealStep;
                if (v.stealFade <= 0.0f) { v.zone = nullptr; break; }
            }
            if (! v.env.isActive()) { v.zone = nullptr; break; }
        }
        if (ended && v.zone != nullptr) { v.zone = nullptr; }
    }
}

void SojuProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear();
    const int n = buffer.getNumSamples();

    if (hasPending.load())
    {
        const juce::SpinLock::ScopedTryLockType sl (swapLock);
        if (sl.isLocked() && retired == nullptr)
        {
            retired = std::move (active);
            active = std::move (pending);
            hasPending = false;
            loopsInPatch = active && active->hasLoops;
            for (auto& v : voices) v.zone = nullptr;
            notifyLoaded = true;
        }
    }
    {
        bool known = false, playing = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto bpm = pos->getBpm()) { hostBpm = (float) *bpm; known = true; }
                playing = pos->getIsPlaying();
                if (auto ppq = pos->getPpqPosition()) blockPpq = *ppq; else playing = false;
            }
        hostKnown = known; hostPlaying = playing;
    }

    int done = 0;
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        const int at = juce::jlimit (0, n, m.samplePosition);
        if (at > done) { renderVoices (buffer, done, at - done); done = at; }
        if (msg.isNoteOn()) startVoice (msg.getNoteNumber(), msg.getVelocity(), at);
        else if (msg.isNoteOff()) stopNote (msg.getNoteNumber());
        else if (msg.isSustainPedalOn()) sustainPedal = true;
        else if (msg.isSustainPedalOff())
        {
            sustainPedal = false;
            for (auto& v : voices) if (v.active() && v.sustained) { v.sustained = false; v.env.noteOff(); }
        }
        else if (msg.isPitchWheel()) bend = (msg.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (auto& v : voices) v.env.noteOff();
    }
    if (done < n) renderVoices (buffer, done, n - done);

    // ---- fx ----
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    hp.process (ctx);
    cutoff.setTargetValue (juce::jmin (toneHz (*pTone), (float) (sr * 0.45)));
    {
        auto* d0 = buffer.getWritePointer (0); auto* d1 = buffer.getWritePointer (1);
        for (int s = 0; s < n; ++s)
        {
            if ((s & 15) == 0) lp.setCutoffFrequency (cutoff.getNextValue()); else cutoff.getNextValue();
            d0[s] = lp.processSample (0, d0[s]);
            d1[s] = lp.processSample (1, d1[s]);
        }
    }
    chorus.setMix (*pMotion / 100.0f * 0.7f);
    chorus.process (ctx);

    // echo: dotted eighth synced to host tempo, filtered feedback, slight stereo offset
    {
        echoWet.setTargetValue (*pEcho / 100.0f * 0.45f);
        const double beat = 60.0 / juce::jlimit (40.0f, 240.0f, hostBpm.load());
        const int dl = juce::jlimit (1, delayBuf.getNumSamples() - 1, (int) (beat * 0.75 * sr));
        const int dr = juce::jlimit (1, delayBuf.getNumSamples() - 1, (int) (dl * 1.02));
        const float fb = 0.38f;
        const float a = std::exp (-2.0f * juce::MathConstants<float>::pi * 4200.0f / (float) sr);
        const int N = delayBuf.getNumSamples();
        auto* b0 = delayBuf.getWritePointer (0); auto* b1 = delayBuf.getWritePointer (1);
        auto* d0 = buffer.getWritePointer (0); auto* d1 = buffer.getWritePointer (1);
        for (int s = 0; s < n; ++s)
        {
            const float yl = b0[(delayWrite - dl + N) % N];
            const float yr = b1[(delayWrite - dr + N) % N];
            fbState[0] = yl + a * (fbState[0] - yl);
            fbState[1] = yr + a * (fbState[1] - yr);
            b0[delayWrite] = d0[s] + fbState[0] * fb;
            b1[delayWrite] = d1[s] + fbState[1] * fb;
            const float w = echoWet.getNextValue();
            d0[s] += yl * w;
            d1[s] += yr * w;
            delayWrite = (delayWrite + 1) % N;
        }
    }
    {
        juce::dsp::Reverb::Parameters rp;
        const float sp = *pSpace / 100.0f;
        rp.roomSize = 0.55f + 0.38f * sp;
        rp.damping = 0.45f;
        rp.wetLevel = 0.36f * sp;
        rp.dryLevel = 1.0f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.process (ctx);
    }
    buffer.applyGain (juce::Decibels::decibelsToGain (pVolume->load()));
    // gentle soft clip above about -2 dBFS so dense chords never hard-clip
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int s = 0; s < n; ++s)
        {
            const float x = d[s], ax = std::abs (x);
            if (ax > 0.8f)
                d[s] = std::copysign (0.8f + 0.2f * std::tanh ((ax - 0.8f) / 0.2f), x);
        }
    }
    midi.clear();
}

void SojuProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = params.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (pack) xml->setAttribute ("pack", pack->folder.getFileName());
    xml->setAttribute ("patch", patchIndex);
    copyXmlToBinary (*xml, dest);
}

void SojuProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml == nullptr || ! xml->hasTagName (params.state.getType()))
        return;
    params.replaceState (juce::ValueTree::fromXml (*xml));
    const auto packName = xml->getStringAttribute ("pack");
    const int patch = xml->getIntAttribute ("patch", 0);
    rescanPacks();
    for (int i = 0; i < (int) packs.size(); ++i)
        if (packs[(size_t) i].getFileName() == packName)
        {
            selectPack (i, patch, false);
            return;
        }
}

juce::AudioProcessorEditor* SojuProcessor::createEditor() { return new SojuEditor (*this); }
} // namespace soju

#if ! SOJU_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new soju::SojuProcessor(); }
#endif
