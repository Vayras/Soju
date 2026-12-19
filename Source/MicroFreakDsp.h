#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace soju
{
enum class EngineMode : int { Classic = 0, Sample, ScanGrains, CloudGrains, HitGrains };
enum class FilterType : int { LP = 0, BP, HP };
enum class CycMode : int { Env = 0, Run, Loop };
enum class LfoShape : int { Sine = 0, Tri, Saw, Square, SampleHold, SlewRandom };
enum class VoiceMode : int { Poly = 0, Para, Mono, Unison };
enum class ArpMode : int { Up = 0, Order, Random, Pattern };
enum class DriveMode : int { Warm = 0, Fold, Crush };
enum class PlayDir : int { Forward = 0, Reverse, PingPong };

// Lightweight per-voice stereo 12 dB/oct TPT State-Variable Filter (Andrew Simper / Cytomic topology)
class VoiceSvf
{
public:
    void reset() noexcept
    {
        ic1eq[0] = ic1eq[1] = 0.0f;
        ic2eq[0] = ic2eq[1] = 0.0f;
    }

    void setParams (double sr, float cutoffHz, float q) noexcept
    {
        const float fc = std::clamp (cutoffHz, 20.0f, (float) (sr * 0.45));
        const float g = std::tan (3.14159265358979323846f * fc / (float) sr);
        k = 1.0f / std::max (0.5f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void process (float& l, float& r, FilterType type) noexcept
    {
        auto tick = [this, type] (float x, int ch) noexcept -> float
        {
            const float v3 = x - ic2eq[ch];
            const float v1 = a1 * ic1eq[ch] + a2 * v3;
            const float v2 = ic2eq[ch] + a2 * ic1eq[ch] + a3 * v3;
            ic1eq[ch] = 2.0f * v1 - ic1eq[ch];
            ic2eq[ch] = 2.0f * v2 - ic2eq[ch];
            if (type == FilterType::LP) return v2;
            if (type == FilterType::BP) return v1;
            return x - k * v1 - v2; // Cytomic TPT SVF HP
        };
        l = tick (l, 0);
        r = tick (r, 1);
    }

private:
    float ic1eq[2] { 0.0f, 0.0f };
    float ic2eq[2] { 0.0f, 0.0f };
    float k = 1.41421356f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
};

// MicroFreak character / waveshaper stage (Warm saturation, West-Coast wavefold, Bit/SR crush)
inline void applyCharacterSample (float& l, float& r, float drive01, DriveMode mode,
                                  float crushHold[2], int& crushCounter) noexcept
{
    const float d = std::clamp (drive01, 0.0f, 1.0f);
    if (d <= 0.002f) return;

    if (mode == DriveMode::Warm)
    {
        const float g = 1.0f + d * 6.0f;
        const float norm = 1.0f / std::tanh (g);
        const float comp = 1.0f / (1.0f + 0.55f * d);
        l = std::tanh (l * g) * norm * comp;
        r = std::tanh (r * g) * norm * comp;
    }
    else if (mode == DriveMode::Fold)
    {
        const float foldG = 1.0f + d * 4.5f;
        const float fl = std::sin (l * foldG);
        const float fr = std::sin (r * foldG);
        const float wet = std::min (1.0f, d * 1.15f);
        l = l * (1.0f - wet) + fl * wet;
        r = r * (1.0f - wet) + fr * wet;
    }
    else // Crush
    {
        const int srDiv = 1 + (int) (d * 18.0f);
        const float levels = std::pow (2.0f, 12.0f - d * 8.5f); // 12-bit down to ~3.5-bit
        if (++crushCounter >= srDiv)
        {
            crushCounter = 0;
            crushHold[0] = std::round (l * levels) / levels;
            crushHold[1] = std::round (r * levels) / levels;
        }
        l = crushHold[0];
        r = crushHold[1];
    }
}

// Block-smoothed waveshaper helper: ramps drive per sample and precomputes Crush coefficients per sub-step.
inline void applyCharacterBlock (float* lBuf, float* rBuf, int n, float& driveCur, float driveTarget,
                                 DriveMode mode, float crushHold[2], int& crushCounter) noexcept
{
    if (n <= 0) return;
    const float dStart = std::clamp (driveCur, 0.0f, 1.0f);
    const float dEnd = std::clamp (driveTarget, 0.0f, 1.0f);
    const float dStep = (dEnd - dStart) / (float) n;
    const float dMid = 0.5f * (dStart + dEnd);
    const int srDiv = 1 + (int) (dMid * 18.0f);
    const float levels = (mode == DriveMode::Crush) ? std::pow (2.0f, 12.0f - dMid * 8.5f) : 1.0f;

    float d = dStart;
    for (int s = 0; s < n; ++s)
    {
        d += dStep;
        const float dc = std::clamp (d, 0.0f, 1.0f);
        if (dc <= 0.002f) continue;

        float l = lBuf[s];
        float r = rBuf[s];
        if (mode == DriveMode::Warm)
        {
            const float g = 1.0f + dc * 6.0f;
            const float norm = 1.0f / std::tanh (g);
            const float comp = 1.0f / (1.0f + 0.55f * dc);
            l = std::tanh (l * g) * norm * comp;
            r = std::tanh (r * g) * norm * comp;
        }
        else if (mode == DriveMode::Fold)
        {
            const float foldG = 1.0f + dc * 4.5f;
            const float fl = std::sin (l * foldG);
            const float fr = std::sin (r * foldG);
            const float wet = std::min (1.0f, dc * 1.15f);
            l = l * (1.0f - wet) + fl * wet;
            r = r * (1.0f - wet) + fr * wet;
        }
        else // Crush
        {
            if (++crushCounter >= srDiv)
            {
                crushCounter = 0;
                crushHold[0] = std::round (l * levels) / levels;
                crushHold[1] = std::round (r * levels) / levels;
            }
            l = crushHold[0];
            r = crushHold[1];
        }
        lBuf[s] = l;
        rBuf[s] = r;
    }
    driveCur = dEnd;
}

static constexpr int kModSources = 5;
static constexpr int kModDests = 7;

inline constexpr const char* kModSourceNames[kModSources] = { "CYC ENV", "AMP ENV", "LFO", "AT / MOD", "KEY / VEL" };
inline constexpr const char* kModDestNames[kModDests] = { "PITCH", "START", "FINE", "TILT", "CUTOFF", "RES", "FX" };
inline constexpr const char* kEngineParamNames[5][3] = {
    { "START", "FINE",    "TILT"   },
    { "START", "LENGTH",  "LOOP"   },
    { "SCAN",  "SIZE",    "CHAOS"  },
    { "POS",   "DENSITY", "SPREAD" },
    { "START", "RATE",    "DECAY"  }
};
inline constexpr const char* kEngineNames[5] = { "Classic", "Sample", "Scan Grains", "Cloud Grains", "Hit Grains" };
inline constexpr const char* kArpRateNames[6] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline constexpr double kArpRateBeats[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };

inline constexpr const char* kLfoSyncLabels[10] = { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline constexpr double kLfoSyncBeats[10] = { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };

inline float lfoRateHz (float norm01) noexcept
{
    const float n = std::clamp (norm01, 0.0f, 1.0f);
    return 0.05f * std::pow (30.0f / 0.05f, n);
}

inline int lfoSyncIndex (float norm01) noexcept
{
    const int i = (int) std::round (std::clamp (norm01, 0.0f, 1.0f) * 9.0f);
    return std::clamp (i, 0, 9);
}

inline float cycTimeSec (float norm01) noexcept
{
    const float n = std::clamp (norm01, 0.0f, 1.0f);
    return 0.002f * std::pow (8.0f / 0.002f, n);
}

inline float glideTimeSec (float norm01) noexcept
{
    const float n = std::clamp (norm01, 0.0f, 1.0f);
    if (n <= 0.001f) return 0.0f;
    return 0.005f * std::pow (1.5f / 0.005f, n);
}

inline uint32_t xorshift32 (uint32_t& state) noexcept
{
    uint32_t x = state ? state : 0x9e3779b9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state = x;
    return x;
}

inline float rand01 (uint32_t& state) noexcept
{
    return (float) (xorshift32 (state) & 0x00ffffffu) / (float) 0x01000000u;
}

inline uint32_t hashStep (uint32_t seed, uint32_t step, uint32_t salt) noexcept
{
    uint32_t h = seed * 747796405u + step * 2891336453u + salt * 1664525u + 1013904223u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

// Precomputed 1024-entry Hann window lookup table with linear interpolation (zero per-sample cos).
inline float hannLut (float phase01) noexcept
{
    static const std::array<float, 1025> kTable = [] () noexcept
    {
        std::array<float, 1025> t {};
        constexpr double twoPi = 6.28318530717958647692;
        for (size_t i = 0; i < t.size(); ++i)
            t[i] = (float) (0.5 - 0.5 * std::cos (twoPi * (double) i / 1024.0));
        return t;
    }();
    const float p = std::clamp (phase01, 0.0f, 1.0f) * 1024.0f;
    const size_t i0 = (size_t) p;
    const size_t i1 = i0 < 1024 ? i0 + 1 : 1024;
    const float frac = p - (float) i0;
    return kTable[i0] + frac * (kTable[i1] - kTable[i0]);
}

// MicroFreak-style Cycling Envelope (Rise/Fall/Shape/Amount with Env/Run/Loop modes)
class CyclingEnv
{
public:
    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate > 1.0 ? sampleRate : 44100.0;
        reset();
    }

    void reset() noexcept
    {
        stage = Stage::Idle;
        phase = 0.0;
        value = 0.0f;
        gate = false;
    }

    void trigger (CycMode mode) noexcept
    {
        gate = true;
        if (mode != CycMode::Run)
        {
            stage = Stage::Rise;
            phase = 0.0;
        }
    }

    void release() noexcept
    {
        gate = false;
    }

    float process (int numSamples, CycMode mode, float riseSec, float fallSec, float shape01, float amount01) noexcept
    {
        const double dt = (double) std::max (1, numSamples) / sr;
        const double rSec = std::max (0.002, (double) riseSec);
        const double fSec = std::max (0.002, (double) fallSec);

        if (mode == CycMode::Run && stage == Stage::Idle)
        {
            stage = Stage::Rise;
            phase = 0.0;
        }

        if (stage == Stage::Rise)
        {
            phase += dt / rSec;
            if (phase >= 1.0)
            {
                phase = std::fmod (phase, 1.0);
                stage = Stage::Fall;
            }
        }
        else if (stage == Stage::Fall)
        {
            phase += dt / fSec;
            if (phase >= 1.0)
            {
                phase = 0.0;
                if (mode == CycMode::Run || (mode == CycMode::Loop && gate))
                    stage = Stage::Rise;
                else
                    stage = Stage::Idle;
            }
        }

        float raw = 0.0f;
        if (stage == Stage::Rise)
            raw = shapeCurve ((float) std::clamp (phase, 0.0, 1.0), shape01);
        else if (stage == Stage::Fall)
            raw = 1.0f - shapeCurve ((float) std::clamp (phase, 0.0, 1.0), 1.0f - shape01);

        value = raw * std::clamp (amount01, 0.0f, 1.0f);
        return value;
    }

    float current() const noexcept { return value; }

private:
    enum class Stage { Idle, Rise, Fall };
    static float shapeCurve (float t, float shape01) noexcept
    {
        // 0.0 = exponential (power 3.0), 0.5 = linear (1.0), 1.0 = logarithmic (0.33)
        const float s = std::clamp (shape01, 0.0f, 1.0f);
        const float expVal = s < 0.5f ? (1.0f + (0.5f - s) * 4.0f) : (1.0f / (1.0f + (s - 0.5f) * 4.0f));
        return std::pow (std::clamp (t, 0.0f, 1.0f), expVal);
    }

    double sr = 44100.0;
    Stage stage = Stage::Idle;
    double phase = 0.0;
    float value = 0.0f;
    bool gate = false;
};

// Free-running or tempo-synced LFO
class ModLfo
{
public:
    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate > 1.0 ? sampleRate : 44100.0;
        reset();
    }

    void reset() noexcept
    {
        phase = 0.0;
        shValue = 0.0f;
        slewTarget = 0.0f;
        slewCur = 0.0f;
        rng = 0x13579bdfu;
        lastValue = 0.0f;
    }

    float process (int numSamples, LfoShape shape, float rateNorm01, bool sync, float hostBpm) noexcept
    {
        const double hz = sync
            ? (std::clamp ((double) hostBpm, 20.0, 300.0) / 60.0) / kLfoSyncBeats[lfoSyncIndex (rateNorm01)]
            : (double) lfoRateHz (rateNorm01);
        const double dt = (double) std::max (1, numSamples) / sr;
        const double inc = hz * dt;
        const double prev = phase;
        phase += inc;
        bool wrapped = false;
        if (phase >= 1.0)
        {
            phase = std::fmod (phase, 1.0);
            wrapped = true;
        }
        if (wrapped || (prev == 0.0 && shValue == 0.0f && slewTarget == 0.0f))
        {
            shValue = rand01 (rng) * 2.0f - 1.0f;
            slewTarget = shValue;
        }

        const float p = (float) phase;
        float out = 0.0f;
        switch (shape)
        {
            case LfoShape::Sine:
                out = std::sin (p * 6.283185307179586f);
                break;
            case LfoShape::Tri:
                out = p < 0.25f ? p * 4.0f : (p < 0.75f ? 2.0f - p * 4.0f : p * 4.0f - 4.0f);
                break;
            case LfoShape::Saw:
                out = 1.0f - 2.0f * p;
                break;
            case LfoShape::Square:
                out = p < 0.5f ? 1.0f : -1.0f;
                break;
            case LfoShape::SampleHold:
                out = shValue;
                break;
            case LfoShape::SlewRandom:
            {
                const float alpha = std::clamp ((float) (inc * 4.0), 0.01f, 1.0f);
                slewCur += (slewTarget - slewCur) * alpha;
                out = slewCur;
                break;
            }
        }
        lastValue = out;
        return out;
    }

    float current() const noexcept { return lastValue; }

private:
    double sr = 44100.0;
    double phase = 0.0;
    float shValue = 0.0f;
    float slewTarget = 0.0f;
    float slewCur = 0.0f;
    float lastValue = 0.0f;
    uint32_t rng = 0x13579bdfu;
};

// Fixed-allocation MicroFreak Arpeggiator with Spice & Dice
struct ArpEvent
{
    int sampleOffset = 0;
    int note = 0;
    int velocity = 0;
    bool isNoteOn = false;
};

class Arpeggiator
{
public:
    static constexpr int kMaxHeld = 32;
    static constexpr int kMaxEvents = 64;

    void prepare (double sampleRate) noexcept
    {
        sr = sampleRate > 1.0 ? sampleRate : 44100.0;
        reset();
    }

    void reset() noexcept
    {
        heldCount = 0;
        latched = false;
        stepIdx = 0;
        samplesToNext = 0.0;
        gateRemaining = -1.0;
        activeNote = -1;
        ratchetRemaining = 0;
        ratchetDelay = 0.0;
        ratchetNote = -1;
        ratchetVel = 0;
        rng = 0x2468ace1u;
    }

    void noteOn (int note, int vel, bool hold) noexcept
    {
        if (hold && latched && physicalHeldCount() == 0)
        {
            heldCount = 0;
            latched = false;
        }
        for (int i = 0; i < heldCount; ++i)
        {
            if (held[(size_t) i].note == note)
            {
                held[(size_t) i].vel = vel;
                held[(size_t) i].physDown = true;
                return;
            }
        }
        if (heldCount < kMaxHeld)
        {
            held[(size_t) heldCount++] = { note, vel, true };
            if (heldCount == 1)
            {
                samplesToNext = 0.0;
                stepIdx = 0;
            }
        }
    }

    void noteOff (int note, bool hold) noexcept
    {
        for (int i = 0; i < heldCount; ++i)
        {
            if (held[(size_t) i].note == note)
            {
                if (hold)
                {
                    held[(size_t) i].physDown = false;
                    latched = true;
                }
                else
                {
                    removeAt (i);
                }
                return;
            }
        }
    }

    void setHold (bool hold) noexcept
    {
        if (! hold && latched)
        {
            for (int i = heldCount - 1; i >= 0; --i)
                if (! held[(size_t) i].physDown)
                    removeAt (i);
            latched = false;
        }
    }

    void allNotesOff (std::array<ArpEvent, kMaxEvents>& out, int& outCount) noexcept
    {
        if (activeNote >= 0 && outCount < kMaxEvents)
            out[(size_t) outCount++] = { 0, activeNote, 0, false };
        activeNote = -1;
        heldCount = 0;
        latched = false;
        gateRemaining = -1.0;
        ratchetRemaining = 0;
        samplesToNext = 0.0;
    }

    void releaseActive (int offset, std::array<ArpEvent, kMaxEvents>& out, int& outCount) noexcept
    {
        if (activeNote >= 0 && outCount < kMaxEvents)
            out[(size_t) outCount++] = { offset, activeNote, 0, false };
        activeNote = -1;
        gateRemaining = -1.0;
        ratchetRemaining = 0;
    }

    bool hasNotes() const noexcept { return heldCount > 0; }
    int currentStep() const noexcept { return stepIdx; }

    struct Settings
    {
        ArpMode mode = ArpMode::Up;
        int rateIdx = 3;      // 0..5 -> 1/4..1/32
        int octaves = 1;      // 1..4
        float gate01 = 0.6f;  // 0.1..1.0
        float spice01 = 0.0f; // 0..1
        uint32_t diceSeed = 1;
        float bpm = 120.0f;
        bool hostPlaying = false;
        double ppqPos = 0.0;
    };

    void processBlock (int numSamples, const Settings& s, std::array<ArpEvent, kMaxEvents>& out, int& outCount) noexcept
    {
        if (numSamples <= 0) return;
        if (heldCount == 0)
        {
            wasHostPlaying = s.hostPlaying;
            lastPpq = s.ppqPos;
            releaseActive (0, out, outCount);
            return;
        }

        const double bpm = std::clamp ((double) s.bpm, 40.0, 240.0);
        const int rIdx = std::clamp (s.rateIdx, 0, 5);
        const double stepBeats = kArpRateBeats[rIdx];
        const double stepSamples = std::max (64.0, (60.0 / bpm) * stepBeats * sr);

        // Lock arp grid to DAW bar 1 when host transport starts or rewinds
        if (s.hostPlaying && (! wasHostPlaying || s.ppqPos < lastPpq - 0.01))
        {
            double frac = std::fmod (std::max (0.0, s.ppqPos), stepBeats);
            const double remainBeats = frac < 1e-4 ? 0.0 : (stepBeats - frac);
            samplesToNext = remainBeats * (60.0 / bpm) * sr;
            stepIdx = (int) std::floor (std::max (0.0, s.ppqPos) / stepBeats + 0.001) & 1023;
        }
        wasHostPlaying = s.hostPlaying;
        lastPpq = s.ppqPos;

        int cursor = 0;
        while (cursor < numSamples)
        {
            double nextEv = (double) (numSamples - cursor);
            if (samplesToNext < nextEv) nextEv = samplesToNext;
            if (gateRemaining >= 0.0 && gateRemaining < nextEv) nextEv = gateRemaining;
            if (ratchetRemaining > 0 && ratchetDelay < nextEv) nextEv = ratchetDelay;

            const int advance = std::max (0, (int) nextEv);
            if (advance == 0 && samplesToNext > 0.0 && (gateRemaining < 0.0 || gateRemaining > 0.0) && (ratchetRemaining == 0 || ratchetDelay > 0.0))
            {
                cursor += 1;
                samplesToNext -= 1.0;
                if (gateRemaining >= 0.0) gateRemaining -= 1.0;
                if (ratchetRemaining > 0) ratchetDelay -= 1.0;
                continue;
            }

            cursor += advance;
            samplesToNext -= advance;
            if (gateRemaining >= 0.0) gateRemaining -= advance;
            if (ratchetRemaining > 0) ratchetDelay -= advance;

            if (gateRemaining >= -0.5 && gateRemaining <= 0.0 && activeNote >= 0)
            {
                if (outCount < kMaxEvents)
                    out[(size_t) outCount++] = { std::min (cursor, numSamples - 1), activeNote, 0, false };
                activeNote = -1;
                gateRemaining = -1.0;
            }

            if (ratchetRemaining > 0 && ratchetDelay <= 0.0)
            {
                if (activeNote >= 0 && outCount < kMaxEvents)
                    out[(size_t) outCount++] = { std::min (cursor, numSamples - 1), activeNote, 0, false };
                if (outCount < kMaxEvents)
                    out[(size_t) outCount++] = { std::min (cursor, numSamples - 1), ratchetNote, ratchetVel, true };
                activeNote = ratchetNote;
                gateRemaining = stepSamples * 0.25;
                --ratchetRemaining;
            }

            if (samplesToNext <= 0.0)
            {
                triggerStep (std::min (cursor, numSamples - 1), s, stepSamples, out, outCount);
                samplesToNext = stepSamples;
            }
        }
    }

private:
    struct HeldNote { int note = 60, vel = 100; bool physDown = true; };

    int physicalHeldCount() const noexcept
    {
        int c = 0;
        for (int i = 0; i < heldCount; ++i) if (held[(size_t) i].physDown) ++c;
        return c;
    }

    void removeAt (int idx) noexcept
    {
        for (int i = idx; i < heldCount - 1; ++i)
            held[(size_t) i] = held[(size_t) (i + 1)];
        --heldCount;
    }

    void triggerStep (int offset, const Settings& s, double stepSamples, std::array<ArpEvent, kMaxEvents>& out, int& outCount) noexcept
    {
        if (activeNote >= 0 && outCount < kMaxEvents)
        {
            out[(size_t) outCount++] = { offset, activeNote, 0, false };
            activeNote = -1;
        }
        if (heldCount <= 0) return;

        // Build ordered pool for Up/Pattern/Random/Order without heap allocation
        std::array<HeldNote, kMaxHeld> pool {};
        for (int i = 0; i < heldCount; ++i) pool[(size_t) i] = held[(size_t) i];
        if (s.mode != ArpMode::Order)
            std::sort (pool.begin(), pool.begin() + heldCount, [] (const HeldNote& a, const HeldNote& b) { return a.note < b.note; });

        const int octCount = std::clamp (s.octaves, 1, 4);
        const int totalSteps = heldCount * octCount;
        int pick = 0;
        switch (s.mode)
        {
            case ArpMode::Up:
            case ArpMode::Order:
                pick = stepIdx % totalSteps;
                break;
            case ArpMode::Random:
                pick = (int) (xorshift32 (rng) % (uint32_t) totalSteps);
                break;
            case ArpMode::Pattern:
            {
                // Deterministic MicroFreak-style shuffled pattern from dice seed
                const int patIdx = stepIdx % std::max (totalSteps, 8);
                pick = (int) (hashStep (s.diceSeed, (uint32_t) patIdx, 7u) % (uint32_t) totalSteps);
                break;
            }
        }

        const int noteIdx = pick % heldCount;
        const int octIdx = pick / heldCount;
        int note = pool[(size_t) noteIdx].note + octIdx * 12;
        int vel = pool[(size_t) noteIdx].vel;
        float gate = std::clamp (s.gate01, 0.1f, 1.0f);

        // Spice & Dice deterministic variations
        const float spice = std::clamp (s.spice01, 0.0f, 1.0f);
        if (spice > 0.01f)
        {
            const uint32_t st = (uint32_t) (stepIdx & 15);
            const float hRest = (float) (hashStep (s.diceSeed, st, 1u) & 0xffffu) / 65535.0f;
            const float hOct  = (float) (hashStep (s.diceSeed, st, 2u) & 0xffffu) / 65535.0f;
            const float hVel  = (float) (hashStep (s.diceSeed, st, 3u) & 0xffffu) / 65535.0f;
            const float hGate = (float) (hashStep (s.diceSeed, st, 4u) & 0xffffu) / 65535.0f;
            const float hRat  = (float) (hashStep (s.diceSeed, st, 5u) & 0xffffu) / 65535.0f;

            if (hRest < spice * 0.30f)
            {
                ++stepIdx;
                return;
            }
            if (hOct < spice * 0.35f)
                note += (hashStep (s.diceSeed, st, 6u) & 1u) ? 12 : -12;
            const float velMul = 1.0f + (hVel * 2.0f - 1.0f) * spice * 0.45f;
            vel = std::clamp ((int) std::round ((float) vel * velMul), 20, 127);
            gate = std::clamp (gate * (1.0f + (hGate * 2.0f - 1.0f) * spice * 0.55f), 0.10f, 0.98f);
            if (hRat < spice * 0.22f)
            {
                ratchetRemaining = 1;
                ratchetDelay = stepSamples * 0.5;
                ratchetNote = std::clamp (note, 0, 127);
                ratchetVel = std::clamp (vel - 12, 20, 127);
                gate = std::min (gate, 0.42f);
            }
        }

        note = std::clamp (note, 0, 127);
        if (outCount < kMaxEvents)
            out[(size_t) outCount++] = { offset, note, vel, true };
        activeNote = note;
        gateRemaining = std::max (32.0, stepSamples * (double) gate);
        ++stepIdx;
    }

    double sr = 44100.0;
    std::array<HeldNote, kMaxHeld> held {};
    int heldCount = 0;
    bool latched = false;
    int stepIdx = 0;
    double samplesToNext = 0.0;
    double gateRemaining = -1.0;
    int activeNote = -1;
    int ratchetRemaining = 0;
    double ratchetDelay = 0.0;
    int ratchetNote = -1;
    int ratchetVel = 0;
    uint32_t rng = 0x2468ace1u;
    bool wasHostPlaying = false;
    double lastPpq = 0.0;
};
} // namespace soju
