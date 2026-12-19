#include "Pack.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

namespace soju
{
static float interp (const std::vector<std::pair<float, float>>& t, float x)
{
    if (x <= t.front().first) return t.front().second;
    for (size_t i = 1; i < t.size(); ++i)
        if (x <= t[i].first)
        {
            auto [x0, y0] = t[i - 1];
            auto [x1, y1] = t[i];
            // interpolate in log space so curves stay smooth on time/frequency values
            const float a = (x - x0) / (x1 - x0);
            return std::exp (std::log (y0) + a * (std::log (y1) - std::log (y0)));
        }
    return t.back().second;
}

float toneHz (float v)      { return 120.0f * std::pow (22000.0f / 120.0f, juce::jlimit (0.0f, 100.0f, v) / 100.0f); }
float attackSec (float v)   { static const std::vector<std::pair<float, float>> t { {0, 0.001f}, {10, 0.006f}, {25, 0.03f}, {40, 0.1f}, {55, 0.3f}, {70, 0.75f}, {85, 1.8f}, {100, 4.0f} }; return interp (t, v); }
float decaySec (float v)    { static const std::vector<std::pair<float, float>> t { {0, 0.005f}, {15, 0.025f}, {30, 0.08f}, {50, 0.28f}, {70, 0.9f}, {85, 2.0f}, {100, 4.0f} }; return interp (t, v); }
float releaseSec (float v)  { static const std::vector<std::pair<float, float>> t { {0, 0.04f}, {15, 0.1f}, {30, 0.25f}, {45, 0.55f}, {60, 1.1f}, {75, 2.2f}, {90, 4.5f}, {100, 8.0f} }; return interp (t, v); }

juce::File defaultPacksFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("soju").getChildFile ("Packs");
}

std::vector<juce::File> findPacks (const juce::File& root)
{
    std::vector<juce::File> out;
    for (auto& d : root.findChildFiles (juce::File::findDirectories, false))
        if (d.getChildFile ("pack.json").existsAsFile())
            out.push_back (d);
    std::sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return out;
}

std::shared_ptr<Pack> Pack::open (const juce::File& folder)
{
    auto json = juce::JSON::parse (folder.getChildFile ("pack.json"));
    if (! json.isObject())
        return {};
    auto p = std::make_shared<Pack>();
    p->folder = folder;
    p->json = json;
    p->name = json.getProperty ("name", folder.getFileName()).toString();
    p->credit = json.getProperty ("credit", {}).toString();
    if (auto a = json.getProperty ("accent", {}).toString(); a.isNotEmpty())
        p->accent = juce::Colour::fromString ("ff" + a.trimCharactersAtStart ("#"));
    // Skip decoding bg.png: the matte-black minimal Arturia UI does not render pack backgrounds.
    if (auto* arr = json.getProperty ("patches", {}).getArray())
        for (int i = 0; i < arr->size(); ++i)
            p->patches.push_back ({ (*arr)[i].getProperty ("name", "Patch").toString(),
                                    (*arr)[i].getProperty ("category", "").toString(), i });
    return p;
}

juce::StringArray Pack::categories() const
{
    juce::StringArray c;
    for (auto& p : patches)
        c.addIfNotAlreadyThere (p.category);
    return c;
}

// Bake an equal-power crossfade into the frames just before loopEnd so the loop is seamless
// with plain wrap-around playback.
static void bakeCrossfade (juce::AudioBuffer<float>& b, int ls, int le, int xf)
{
    const int n = b.getNumSamples();
    if (n <= 1 || b.getNumChannels() <= 0) return;
    ls = juce::jlimit (0, n - 1, ls);
    le = juce::jlimit (0, n - 1, le);
    if (le <= ls) return;
    xf = juce::jmin (xf, ls, (le - ls) / 2);
    if (xf < 8) return;
    // alike material (a steady tone) adds in amplitude: fade linearly; unlike material adds in power
    double xy = 0, xx = 0, yy = 0;
    {
        auto* d = b.getReadPointer (0);
        for (int i = 0; i < xf; ++i) { const double x = d[le - xf + 1 + i], y = d[ls - xf + i]; xy += x * y; xx += x * x; yy += y * y; }
    }
    const bool linear = xy / std::sqrt (xx * yy + 1e-12) > 0.5;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        auto* d = b.getWritePointer (ch);
        for (int i = 0; i < xf; ++i)
        {
            const float t = (float) (i + 1) / (float) (xf + 1);
            const float fo = linear ? 1.0f - t : std::cos (t * juce::MathConstants<float>::halfPi);
            const float fi = linear ? t : std::sin (t * juce::MathConstants<float>::halfPi);
            const int dst = le - xf + 1 + i;       // tail of loop
            const int src = ls - xf + i;           // material leading into loop start (le -> ls is then continuous)
            d[dst] = d[dst] * fo + d[src] * fi;
        }
    }
}

static std::vector<float> frameRms (const juce::AudioBuffer<float>& b, int n, int hop)
{
    const int nch = b.getNumChannels(), nf = n / hop;
    std::vector<float> rms ((size_t) juce::jmax (0, nf));
    for (int f = 0; f < nf; ++f)
    {
        double acc = 0;
        for (int ch = 0; ch < nch; ++ch)
        {
            auto* d = b.getReadPointer (ch, f * hop);
            for (int i = 0; i < hop; ++i) acc += d[i] * d[i];
        }
        rms[(size_t) f] = (float) std::sqrt (acc / (hop * nch));
    }
    return rms;
}

// Move a loop start to the nearby point where the waveform leading into it best matches the one leading into the end.
static int alignLoopStart (const juce::AudioBuffer<float>& b, int a, int e, double sr, int minA, int maxA)
{
    const int nch = b.getNumChannels();
    const int W = juce::jmax (256, (int) (sr * 0.012)), D = (int) (sr * 0.02);
    if (nch <= 0 || e - W < 0) return a;
    const float* c0 = b.getReadPointer (0);
    const float* c1 = nch > 1 ? b.getReadPointer (1) : nullptr;
    auto mono = [c0, c1] (int i) noexcept { return c1 ? (c0[i] + c1[i]) : c0[i]; };
    double bb = 0; for (int j = 0; j < W; ++j) { const float y = mono (e - W + j); bb += (double) y * y; }
    double best = -2.0; int bestA = a;
    const int hiC = juce::jmin (maxA, a + D);
    for (int c = juce::jmax (W + 1, minA, a - D); c <= hiC; c += 2)
    {
        double xy = 0, xx = 0;
        for (int j = 0; j < W; j += 2) { const float x = mono (c - W + j), y = mono (e - W + j); xy += (double) x * y; xx += (double) x * x; }
        const double r = xy / std::sqrt (xx * bb + 1e-12);
        if (r > best) { best = r; bestA = c; }
    }
    return bestA;
}

// Sustained sounds recorded without a loop (a flute, a voice, a bowed note) stop when the sample runs out, even with
// the key still held. Find a stretch of the sample where the level holds steady, line the loop start up with the
// waveform at the loop end, and bake a long crossfade, so the note holds for as long as the key does. Sounds that die
// away by themselves (plucks, hits, pianos) are left alone. Returns true when a loop was made.
static bool autoLoop (Zone& z)
{
    const int n = z.data.getNumSamples(), nch = z.data.getNumChannels();
    const double sr = z.sampleRate;
    if (n < (int) (sr * 0.6)) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 1 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    const int hop = juce::jmax (64, (int) (sr * 0.01));
    const auto rms = frameRms (z.data, n, hop);
    const int nf = (int) rms.size();
    if (nf < 40) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 2 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    int p = 0;
    for (int f = 1; f < nf; ++f) if (rms[(size_t) f] > rms[(size_t) p]) p = f;
    const float pk = rms[(size_t) p];
    if (pk < 1e-5f) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 3 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    auto median = [&] (int f0, int f1)
    {
        std::vector<float> v (rms.begin() + f0, rms.begin() + juce::jmax (f0 + 1, f1));
        std::nth_element (v.begin(), v.begin() + (long) v.size() / 2, v.end());
        return v[v.size() / 2];
    };
    const int b0 = juce::jmin (nf - 2, p + 5), b1 = juce::jmax (b0 + 1, (int) (nf * 0.9));
    if (b1 - b0 < 20) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 4 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    const float m = median (b0, b1);
    if (m < pk * 0.12f) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 5 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }                                  // mostly a decay: a hit or a pluck
    int tEnd = nf - 1;                                                 // where the release tail starts
    while (tEnd > p && rms[(size_t) tEnd] < m * 0.5f) --tEnd;
    const int fb = tEnd - 3;
    if (fb - b0 < (int) (0.4 * sr / hop)) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 6 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    const float early = median (b0, b0 + juce::jmax (1, (fb - b0) / 3));
    const float lvl = median (juce::jmax (b0, fb - 10), fb + 1);
    if (lvl < early * 0.5f) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 7 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }                              // dying away through the body: let it ring out
    int fa = fb;                                                       // the steady stretch that ends at fb
    const int maxF = (int) (4.0 * sr / hop);
    auto sm = [&] (int f) { float a = 0; int c = 0; for (int i = juce::jmax (0, f - 2); i <= juce::jmin (nf - 1, f + 2); ++i) { a += rms[(size_t) i]; ++c; } return a / (float) c; };
    while (fa - 1 > b0 && fb - fa < maxF && sm (fa - 1) > lvl * 0.55f && sm (fa - 1) < lvl * 1.8f) --fa;
    if (fb - fa < (int) (0.2 * sr / hop)) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 8 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    const int e = juce::jlimit (0, n - 1, fb * hop);
    if (e <= (int) (0.18 * sr)) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 9 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    const int a = alignLoopStart (z.data, fa * hop, e, sr, 0, e - (int) (0.18 * sr));
    if (e - a < (int) (0.18 * sr) || a < 0) { if (std::getenv ("SOJU_LOOPDBG")) std::fprintf (stderr, "autoloop reject 9 (root %d, %.2fs)\n", z.root, z.data.getNumSamples() / z.sampleRate); return false; }
    z.loopStart = a; z.loopEnd = e;
    bakeCrossfade (z.data, a, e, juce::jmin ((int) (0.25 * sr), (e - a) / 2, a));
    if (e + 1 < n) z.data.setSize (nch, e + 1, true);
    return true;
}

// Loops that came with the sample: the short crossfades of the original discs leave long loops with an audible seam,
// and a short loop at the end of a long sustained sound repeats too obviously. Stretch such a loop back over the steady
// part of the sound (up to four seconds) and bake a long crossfade. Short waveform loops and rhythmic loops are kept.
static void improveLoop (Zone& z, int xfHint)
{
    const int n = z.data.getNumSamples();
    if (n <= 1) return;
    const double sr = z.sampleRate;
    int ls = juce::jlimit (0, n - 1, z.loopStart);
    const int le = juce::jlimit (0, n - 1, z.loopEnd);
    if (le <= ls) return;
    z.loopStart = ls;
    z.loopEnd = le;
    const int ll = le - ls + 1;
    if (ll < (int) (0.15 * sr) || ls < (int) (0.2 * sr) || z.bpm > 0)
    {
        bakeCrossfade (z.data, ls, le, xfHint);
        return;
    }
    const int hop = juce::jmax (64, (int) (sr * 0.01));
    const auto rms = frameRms (z.data, le + 1, hop);
    const int nf = (int) rms.size();
    int f = ls / hop;
    if (nf > 20 && f < nf)
    {
        int p = 0;
        for (int i = 1; i < nf; ++i) if (rms[(size_t) i] > rms[(size_t) p]) p = i;
        double acc = 0; for (int i = f; i < nf; ++i) acc += rms[(size_t) i];
        const float m = (float) (acc / juce::jmax (1, nf - f));
        const int minF = p + (int) (0.2 * sr / hop), maxF = (int) (4.0 * sr / hop);
        const int f0 = f;
        while (f - 1 >= minF && nf - (f - 1) <= maxF && rms[(size_t) f - 1] > m * 0.7f && rms[(size_t) f - 1] < m * 1.45f) --f;
        if (f0 - f >= (int) (0.1 * sr / hop))
            ls = alignLoopStart (z.data, f * hop, le + 1, sr, 0, ls);
    }
    z.loopStart = juce::jlimit (0, le - 1, ls);
    bakeCrossfade (z.data, z.loopStart, le, juce::jmax (xfHint, juce::jmin ((int) (0.25 * sr), (le - z.loopStart + 1) / 3)));
}

void Patch::buildKeymap()
{
    bool cov[128] = {}, fx[128] = {};
    for (auto& z : zones)
        for (int k = juce::jmax (0, z.lo); k <= juce::jmin (127, z.hi); ++k) { cov[k] = true; fx[k] = fx[k] || z.fixed; }
    int mn = -1, mx = -1;
    for (int k = 0; k < 128; ++k) { mapKey[k] = (signed char) k; mapShift[k] = 0; if (cov[k]) { if (mn < 0) mn = k; mx = k; } }
    if (mn < 0) return;
    auto nearest = [&] (int k)
    {
        for (int d = 0; d < 128; ++d)
        {
            if (k - d >= mn && cov[k - d]) return k - d;
            if (k + d <= mx && cov[k + d]) return k + d;
        }
        return mn;
    };
    for (int n = 0; n < 128; ++n)
    {
        if (cov[n]) continue;
        const int near = nearest (juce::jlimit (mn, mx, n));
        if (! fx[near]) { mapKey[n] = (signed char) near; continue; }   // pitched: the voice follows the real key
        int f = n, sh = 0;
        while (f < mn) { f += 12; sh -= 12; }
        while (f > mx && f - 12 >= mn) { f -= 12; sh += 12; }
        if (f > mx) { if (n > mx) { f -= 12; sh += 12; } f = juce::jlimit (mn, mx, f); }
        mapKey[n] = (signed char) nearest (f);
        mapShift[n] = (signed char) juce::jlimit (-48, 48, sh);
    }
}

bool tryAutoLoopZone (Zone& z) { return autoLoop (z); }

int detectSampleRootNote (const juce::AudioBuffer<float>& buf, double sr)
{
    const int n = buf.getNumSamples();
    const int nch = buf.getNumChannels();
    if (n < 2048 || nch <= 0 || sr <= 1000.0)
        return 60;

    int start = juce::jmin (n / 4, (int) (sr * 0.04));
    if (n - start < 2048) start = 0;
    const int winLen = juce::jmin (8192, n - start);
    if (winLen < 1024) return 60;

    std::vector<float> mono ((size_t) winLen, 0.0f);
    const float* c0 = buf.getReadPointer (0, start);
    const float* c1 = nch > 1 ? buf.getReadPointer (1, start) : nullptr;
    double mean = 0.0;
    for (int i = 0; i < winLen; ++i)
    {
        const float x = c1 ? 0.5f * (c0[i] + c1[i]) : c0[i];
        mono[(size_t) i] = x;
        mean += (double) x;
    }
    mean /= (double) winLen;
    for (int i = 0; i < winLen; ++i)
        mono[(size_t) i] -= (float) mean;

    const int minLag = juce::jmax (16, (int) std::floor (sr / 1050.0));
    const int maxLag = juce::jmin (winLen / 2, (int) std::ceil (sr / 65.0));
    if (maxLag <= minLag + 2) return 60;

    std::vector<float> corr ((size_t) (maxLag + 1), 0.0f);
    float bestCorr = 0.0f;
    int bestLag = -1;

    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        const int count = winLen - lag;
        double xy = 0.0, xx = 0.0, yy = 0.0;
        for (int i = 0; i < count; i += 2)
        {
            const double a = mono[(size_t) i];
            const double b = mono[(size_t) (i + lag)];
            xy += a * b;
            xx += a * a;
            yy += b * b;
        }
        const double denom = std::sqrt (xx * yy);
        const float r = denom > 1e-9 ? (float) (xy / denom) : 0.0f;
        corr[(size_t) lag] = r;
        if (r > bestCorr) { bestCorr = r; bestLag = lag; }
    }

    if (bestCorr <= 0.65f || bestLag <= 0)
        return 60;

    // Pick the first local peak above 0.65 (and >= 90% of global max) to avoid octave-down subharmonic errors.
    const float thresh = juce::jmax (0.65f, bestCorr * 0.90f);
    int chosenLag = bestLag;
    for (int lag = minLag + 1; lag < maxLag; ++lag)
    {
        const float r = corr[(size_t) lag];
        if (r >= thresh && r >= corr[(size_t) (lag - 1)] && r >= corr[(size_t) (lag + 1)])
        {
            chosenLag = lag;
            break;
        }
    }

    const double freq = sr / (double) chosenLag;
    if (freq < 60.0 || freq > 1100.0) return 60;
    const int midi = (int) std::round (69.0 + 12.0 * std::log2 (freq / 440.0));
    return juce::jlimit (36, 84, midi);
}

void computeWavePreview (Patch& patch)
{
    patch.wavePreview.fill (0.0f);
    patch.waveLoopStart01 = patch.waveLoopEnd01 = -1.0f;
    if (patch.zones.empty()) return;

    const Zone* rep = &patch.zones.front();
    for (const auto& z : patch.zones)
    {
        if (z.lo <= 54 && z.hi >= 48) { rep = &z; break; }
        if (z.lo <= 60 && z.hi >= 60) { rep = &z; }
    }
    const int n = rep->data.getNumSamples();
    const int nch = rep->data.getNumChannels();
    if (n <= 0 || nch <= 0) return;

    float maxPk = 0.0f;
    for (int b = 0; b < Patch::kWaveBins; ++b)
    {
        const int s0 = (int) ((long long) b * n / Patch::kWaveBins);
        const int s1 = juce::jmax (s0 + 1, (int) ((long long) (b + 1) * n / Patch::kWaveBins));
        float pk = 0.0f;
        const int stride = juce::jmax (1, (s1 - s0) / 64);
        for (int i = s0; i < juce::jmin (n, s1); i += stride)
        {
            float v = 0.0f;
            for (int c = 0; c < nch; ++c)
                v = juce::jmax (v, std::abs (rep->data.getSample (c, i)));
            if (v > pk) pk = v;
        }
        patch.wavePreview[(size_t) b] = pk;
        if (pk > maxPk) maxPk = pk;
    }
    if (maxPk > 1e-5f)
    {
        const float inv = 1.0f / maxPk;
        for (auto& v : patch.wavePreview) v *= inv;
    }
    if (rep->loopEnd > rep->loopStart && rep->loopStart >= 0 && rep->loopEnd < n)
    {
        patch.waveLoopStart01 = (float) rep->loopStart / (float) n;
        patch.waveLoopEnd01   = (float) rep->loopEnd / (float) n;
    }
}

// Some legacy Meltdown exports contain unrelated 8 KiB Akai blocks after
// the 192-byte S3000 header. Test the actual PCM, not a list of note names.
// A healthy attack may have large slopes, but not repeatedly at this offset.
static bool hasBrokenBlocks (const float* x, int length)
{
    constexpr int block = 4096, header = 96;
    int checks = 0, jumps = 0;
    for (int i = block - header; i + 2 < length; i += block)
    {
        const float jump = std::abs (x[i] - x[i - 1]);
        const float nearby = 0.5f * (std::abs (x[i - 1] - x[i - 2]) + std::abs (x[i + 1] - x[i]));
        if (jump > 0.025f && jump > 5.0f * nearby) ++jumps;
        ++checks;
    }
    return checks >= 8 && jumps * 3 >= checks;
}

static void recoverPadZones (std::vector<Zone>& zones)
{
    std::vector<bool> damaged (zones.size());
    for (size_t i = 0; i < zones.size(); ++i)
    {
        auto& buf = zones[i].data;
        const int n = buf.getNumSamples();
        const bool left = hasBrokenBlocks (buf.getReadPointer (0), n);
        const bool right = buf.getNumChannels() == 1 ? left : hasBrokenBlocks (buf.getReadPointer (1), n);
        if (left != right)
            buf.copyFrom (left ? 0 : 1, 0, buf.getReadPointer (left ? 1 : 0), n);
        damaged[i] = left && right;
    }
    for (size_t i = 0; i < zones.size(); ++i)
    {
        if (! damaged[i]) continue;
        auto& dst = zones[i];
        const Zone* best = nullptr;
        int distance = 13;
        for (size_t j = 0; j < zones.size(); ++j)
        {
            const auto& src = zones[j];
            const int diff = std::abs (src.root - dst.root);
            if (damaged[j] || diff >= distance || src.fixed || dst.fixed
                || src.vlo != dst.vlo || src.vhi != dst.vhi || src.pan != dst.pan) continue;
            best = &src;
            distance = diff;
        }
        if (best == nullptr) continue;
        // Retain the destination key range and mix. Transpose from the donor's
        // recorded root and use its own loop points, including the baked fade.
        dst.data.makeCopyOf (best->data);
        dst.sampleRate = best->sampleRate;
        dst.root = best->root;
        dst.tune = best->tune;
        dst.loopStart = best->loopStart;
        dst.loopEnd = best->loopEnd;
    }
}

std::shared_ptr<const Patch> Pack::loadPatch (int index, juce::AudioFormatManager& fm) const
{
    auto* arr = json.getProperty ("patches", {}).getArray();
    if (arr == nullptr || index < 0 || index >= arr->size())
        return {};
    const juce::var pj = (*arr)[index];
    auto patch = std::make_shared<Patch>();
    patch->name = pj.getProperty ("name", "Patch").toString();
    patch->category = pj.getProperty ("category", "").toString();
    patch->gain = (float) (double) pj.getProperty ("gain", 1.0);
    patch->velocity = (float) (double) pj.getProperty ("velocity", 0.7);
    patch->oneshot = (bool) pj.getProperty ("oneshot", false);
    if (auto d = pj.getProperty ("defaults", {}); d.isObject())
    {
        auto get = [&d] (const char* k, float def) { return (float) (double) d.getProperty (k, def); };
        patch->defaults = { get ("tone", 100), get ("attack", 0), get ("release", 30),
                            get ("motion", 0), get ("echo", 0), get ("space", 20) };
    }
    if (auto* zs = pj.getProperty ("zones", {}).getArray())
    {
        struct DecodedFile { juce::AudioBuffer<float> buf; double sr = 44100.0; };
        std::unordered_map<std::string, DecodedFile> fileCache;
        for (auto& zj : *zs)
        {
            auto file = folder.getChildFile (zj.getProperty ("file", "").toString());
            const std::string key = file.getFullPathName().toStdString();
            auto it = fileCache.find (key);
            if (it == fileCache.end())
            {
                std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (file));
                if (r == nullptr)
                    continue;
                DecodedFile df;
                df.sr = r->sampleRate;
                const int fullLen = (int) r->lengthInSamples;
                if (fullLen <= 16)
                    continue;
                const int ch = (int) juce::jmin (2u, r->numChannels);
                df.buf.setSize (ch, fullLen);
                r->read (&df.buf, 0, fullLen, 0, true, ch > 1);
                it = fileCache.emplace (key, std::move (df)).first;
            }
            const DecodedFile& df = it->second;
            const int total = df.buf.getNumSamples();
            if (total <= 16)
                continue;
            const double fileSr = df.sr;
            Zone z;
            const int start = juce::jlimit (0, total, (int) zj.getProperty ("start", 0));
            int ls = -1, le = -1;
            if (auto* loop = zj.getProperty ("loop", {}).getArray(); loop != nullptr && loop->size() == 2)
            {
                ls = (int) (*loop)[0];
                le = (int) (*loop)[1];
            }
            int len = total - start;
            if (le > 0 && le >= start) len = juce::jmin (len, le - start + 1);
            const int end = (int) zj.getProperty ("end", 0);   // exclusive; 0 = to the end of the file
            const bool sliced = end > start && le < 0;
            if (sliced) len = juce::jmin (len, end - start);
            if (len <= 16)
                continue;
            const int ch = df.buf.getNumChannels();
            z.data.setSize (ch, len);
            for (int c = 0; c < ch; ++c)
                z.data.copyFrom (c, 0, df.buf, c, start, len);
            z.sampleRate = fileSr;
            z.root = (int) zj.getProperty ("root", 60);
            z.lo = (int) zj.getProperty ("lo", 0);
            z.hi = (int) zj.getProperty ("hi", 127);
            z.vlo = (int) zj.getProperty ("vlo", 0);
            z.vhi = (int) zj.getProperty ("vhi", 127);
            z.tune = (float) (double) zj.getProperty ("tune", 0.0);
            z.gain = (float) (double) zj.getProperty ("gain", 1.0);
            z.pan = juce::jlimit (-1.0f, 1.0f, (float) (double) zj.getProperty ("pan", 0.0));
            z.group = (int) zj.getProperty ("group", 0);
            z.fixed = (bool) zj.getProperty ("fixed", false);
            z.bpm = (float) (double) zj.getProperty ("bpm", 0.0);
            z.beats = (float) (double) zj.getProperty ("beats", 0.0);
            if (auto* sl = zj.getProperty ("slices", {}).getArray())
                for (auto& v : *sl)
                {
                    const int f = (int) v - start;
                    if (f >= 0 && f < len && (z.slices.empty() || f > z.slices.back() + (int) (0.07 * fileSr))) z.slices.push_back (f);   // hits closer than 70 ms are one hit
                }
            if (sliced || start > 0)
            {
                // short fades so slices cut from the middle of a recording never click
                const int fi = start > 0 ? juce::jmin (len / 4, (int) (fileSr * 0.0008)) : 0;
                const int fo = sliced ? juce::jmin (len / 4, (int) (fileSr * 0.004)) : 0;
                for (int c = 0; c < z.data.getNumChannels(); ++c)
                {
                    auto* d = z.data.getWritePointer (c);
                    for (int i = 0; i < fi; ++i) d[i] *= (float) i / (float) fi;
                    for (int i = 0; i < fo; ++i) d[len - 1 - i] *= (float) i / (float) fo;
                }
            }
            if (ls >= start && le > ls)
            {
                const int cls = juce::jlimit (0, len - 1, ls - start);
                const int cle = juce::jlimit (0, len - 1, le - start);
                if (cle > cls)
                {
                    z.loopStart = cls;
                    z.loopEnd = cle;
                    improveLoop (z, (int) zj.getProperty ("xfade", 0));
                }
            }
            if (z.loopStart < 0 && ! z.fixed && ! patch->oneshot && ! sliced && z.bpm <= 0)
                autoLoop (z);
            if (z.bpm > 0 && z.beats > 0) patch->hasLoops = true;
            patch->zones.push_back (std::move (z));
        }
    }
    if (name == "Meltdown" && patch->category == "Pads")
        recoverPadZones (patch->zones);
    patch->buildKeymap();
    computeWavePreview (*patch);
    return patch;
}
} // namespace soju
