// Library test rig: soju_rig <packIndex> [firstPatch lastPatch]
// Renders every patch of a pack on a grid of keys (held 4.5 s) through the real processor and prints one CSV row per
// note: level, when the sound died under a held key, how periodic / deep its level wobble is, and (with a host tempo)
// how much of a synced loop is silence.   env: RIG_BPM = comma list of host tempo factors for loops (default 0.75,1.3)
#include "../Source/PluginProcessor.h"
#include <juce_events/juce_events.h>

struct Head : juce::AudioPlayHead
{
    double bpm = 120, ppq = 0;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (true); return p; }
};

static const double SR = 44100.0;
static const int BLK = 512;

struct Res { float peakDb, endT, period, corr, depth, gap; };

static Res analyse (const std::vector<float>& x, double hold)
{
    const int hop = 220;                       // 5 ms
    const int nf = (int) x.size() / hop;
    std::vector<float> e ((size_t) nf);
    float pk = 0;
    for (int f = 0; f < nf; ++f)
    {
        double a = 0; for (int i = 0; i < hop; ++i) { const float v = x[(size_t) (f * hop + i)]; a += v * v; pk = std::max (pk, std::abs (v)); }
        e[(size_t) f] = (float) std::sqrt (a / hop);
    }
    Res r { 20.0f * std::log10 (pk + 1e-9f), -1, 0, 0, 0, 0 };
    if (pk < 1e-4f) return r;
    float em = 0; for (float v : e) em = std::max (em, v);
    const int hf = (int) (hold * SR / hop);
    // when did it go quiet (40 dB under its loudest) and stay quiet until the key came up?
    int last = hf - 1;
    while (last > 0 && e[(size_t) last] < em * 0.01f) --last;
    if (last < hf - 20) r.endT = (float) ((last + 1) * hop / SR);
    // level wobble between 0.6 s and the end of the hold
    const int a = (int) (0.6 * SR / hop), b = hf - 4;
    if (b - a > 200 && r.endT < 0)
    {
        double mean = 0; for (int i = a; i < b; ++i) mean += e[(size_t) i]; mean /= (b - a);
        double var = 0; for (int i = a; i < b; ++i) { const double d = e[(size_t) i] - mean; var += d * d; }
        r.depth = (float) (std::sqrt (var / (b - a)) / (mean + 1e-9));
        double best = 0; int bl = 0;
        for (int lag = 6; lag <= 240; ++lag)   // 30 ms .. 1.2 s
        {
            double c = 0; for (int i = a; i + lag < b; ++i) c += (e[(size_t) i] - mean) * (e[(size_t) (i + lag)] - mean);
            c /= (var + 1e-12) * (double) (b - a - lag) / (double) (b - a);
            if (c > best) { best = c; bl = lag; }
        }
        r.period = bl * 5.0f; r.corr = (float) best;
        int g = 0; for (int i = a; i < b; ++i) if (e[(size_t) i] < em * 0.006f) ++g;
        r.gap = (float) g / (float) (b - a);
    }
    return r;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2) return 1;
    const int pack = std::atoi (argv[1]);
    soju::SojuProcessor p;
    p.prepareToPlay (SR, BLK);
    p.selectPack (pack, 0, true);
    const int count = p.patchCount();
    const int first = argc > 3 ? std::atoi (argv[2]) : 0, lastP = argc > 3 ? std::min (count - 1, std::atoi (argv[3])) : count - 1;
    std::vector<double> factors { 0.75, 1.3 };
    if (const char* envBpm = std::getenv ("RIG_BPM"))
    {
        std::vector<double> parsed;
        juce::StringArray tokens;
        tokens.addTokens (envBpm, ",", "");
        for (auto& tok : tokens)
        {
            const double val = tok.trim().getDoubleValue();
            if (val > 0.0) parsed.push_back (val);
        }
        if (! parsed.empty()) factors = std::move (parsed);
    }
    juce::AudioBuffer<float> blk (2, BLK);
    const soju::Patch* prev = nullptr;
    const double hold = 4.5;
    for (int pi = first; pi <= lastP; ++pi)
    {
        p.setPlayHead (nullptr);
        prev = p.activePatchForTests();
        p.selectPatch (pi, true);
        for (int i = 0; i < 6000; ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (3);
            juce::MidiBuffer m; p.processBlock (blk, m);
            if (p.activePatchForTests() != prev && p.activePatchForTests() != nullptr && i > 2) break;
        }
        const soju::Patch* pt = p.activePatchForTests();
        prev = pt;
        if (pt == nullptr) continue;
        std::vector<int> notes;
        for (int n = 24; n <= 108; n += 4) notes.push_back (n);
        for (int pass = 0; pass < 1 + (pt->hasLoops ? (int) factors.size() : 0); ++pass)
        {
            for (int note : notes)
            {
                const soju::Zone* zs[8];
                const int nz = pt->findZones (note, 100, zs);
                if (nz == 0) { std::printf ("%d,%d,\"%s\",%d,%d,0,-200,-1,0,0,0,0,0,0,0,0\n", pack, pi, pt->name.toRawUTF8(), (int) pt->oneshot, note); continue; }
                const soju::Zone& z = *zs[0];
                if (pass > 0 && ! (z.bpm > 0)) continue;
                Head head;
                double bpm = 0;
                if (pass > 0) { bpm = z.bpm * factors[(size_t) pass - 1]; head.bpm = bpm; p.setPlayHead (&head); }
                else p.setPlayHead (nullptr);
                p.prepareToPlay (SR, BLK);
                std::vector<float> x;
                const int on = (int) (hold * SR), total = (int) ((hold + 0.3) * SR);
                for (int pos = 0; pos < total; pos += BLK)
                {
                    juce::MidiBuffer m;
                    if (pos == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
                    if (pos <= on && on < pos + BLK) m.addEvent (juce::MidiMessage::noteOff (1, note), on - pos);
                    p.processBlock (blk, m);
                    head.ppq += BLK / SR * head.bpm / 60.0;
                    for (int s = 0; s < BLK; ++s) x.push_back (0.5f * (blk.getSample (0, s) + blk.getSample (1, s)));
                }
                const Res r = analyse (x, hold);
                const bool looped = z.loopEnd > z.loopStart && z.loopStart >= 0;
                std::printf ("%d,%d,\"%s\",%d,%d,%.1f,%.1f,%.2f,%.0f,%.2f,%.3f,%.3f,%d,%d,%.2f,%d\n", pack, pi, pt->name.toRawUTF8(), (int) pt->oneshot, note, bpm,
                             r.peakDb, r.endT, r.period, r.corr, r.depth, r.gap, (int) z.fixed, (int) looped,
                             looped ? (z.loopEnd - z.loopStart + 1) / z.sampleRate : z.data.getNumSamples() / z.sampleRate, note - z.root);
            }
        }
        std::fflush (stdout);
    }
    return 0;
}
