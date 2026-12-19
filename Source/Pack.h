#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <memory>
#include <vector>

namespace soju
{
// One key/velocity zone, already decoded to float and with its loop crossfade baked in.
struct Zone
{
    juce::AudioBuffer<float> data;   // 1 or 2 channels
    double sampleRate = 44100.0;
    int root = 60, lo = 0, hi = 127, vlo = 0, vhi = 127;
    float tune = 0.0f;               // semitones
    float gain = 1.0f;               // linear
    float pan = 0.0f;                // -1 (left) .. 1 (right)
    int loopStart = -1, loopEnd = -1; // frames, inclusive end; -1 = one-shot
    int group = 0;
    bool fixed = false;              // plays at its recorded pitch on every key (FX, loops, breaks)
    float bpm = 0.0f;                // tempo the recording was made at (0 = not a loop)
    float beats = 0.0f;              // its length in beats
    std::vector<int> slices;         // hit positions (frames) for transient-preserving stretch; empty = granular                   // choke group: a new note in the same group cuts the old one (0 = none)
};

struct PatchDefaults
{
    float tone = 100, attack = 0, release = 30, motion = 0, echo = 0, space = 20;
};

struct PatchInfo
{
    juce::String name, category;
    int index = 0;
};

// A loaded, playable patch. Immutable once built; shared with the audio thread.
struct Patch
{
    juce::String name, category;
    float gain = 1.0f;
    float velocity = 0.7f;          // 0 = no velocity response, 1 = full
    bool oneshot = false;           // ignore note-off: samples play to their end (drums, chops)
    bool hasLoops = false;          // some zone carries a tempo: follows the host when sync is on
    PatchDefaults defaults;
    std::vector<Zone> zones;
    static constexpr int kWaveBins = 96;
    std::array<float, kWaveBins> wavePreview {};
    float waveLoopStart01 = -1.0f, waveLoopEnd01 = -1.0f;

    // every key plays: keys no zone covers borrow the nearest one (fixed-pitch material is folded in by octaves
    // and transposed by mapShift semitones)
    signed char mapKey[128], mapShift[128];
    void buildKeymap();

    // All zones that should sound for this note/velocity (layers and stereo pairs). Returns count (max 8).
    int findZones (int note, int vel, const Zone** out) const noexcept
    {
        note = mapKey[note & 127];
        int n = 0;
        for (auto& z : zones)
            if (note >= z.lo && note <= z.hi && vel >= z.vlo && vel <= z.vhi && n < 8)
                out[n++] = &z;
        if (n == 0) // velocity gap fallback: nearest velocity layer on this key
        {
            const Zone* best = nullptr; int bestD = 999;
            for (auto& z : zones)
                if (note >= z.lo && note <= z.hi)
                {
                    const int d = vel < z.vlo ? z.vlo - vel : vel - z.vhi;
                    if (d < bestD) { bestD = d; best = &z; }
                }
            if (best) out[n++] = best;
        }
        return n;
    }
};

// Pack on disk: <Packs>/<Pack>/pack.json + samples/ + optional skin/
struct Pack
{
    juce::File folder;
    juce::String name, credit;
    juce::Colour accent { 0xffffb35c };
    juce::Image background;          // optional skin/bg.png (2x)
    juce::var json;
    std::vector<PatchInfo> patches;

    static std::shared_ptr<Pack> open (const juce::File& folder);
    std::shared_ptr<const Patch> loadPatch (int index, juce::AudioFormatManager&) const;
    juce::StringArray categories() const;
};

void computeWavePreview (Patch& patch);
bool tryAutoLoopZone (Zone& z);
int detectSampleRootNote (const juce::AudioBuffer<float>& buf, double sr);

juce::File defaultPacksFolder();
std::vector<juce::File> findPacks (const juce::File& root);

// Knob curves: 0..100 -> engine value
float toneHz (float v);
float attackSec (float v);
float decaySec (float v);
float releaseSec (float v);
} // namespace soju
