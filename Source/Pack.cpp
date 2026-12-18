#include "Pack.h"
#include <cmath>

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
    if (auto bg = json.getProperty ("background", {}).toString(); bg.isNotEmpty())
        p->background = juce::ImageFileFormat::loadFrom (folder.getChildFile (bg));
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
    xf = juce::jmin (xf, ls, (le - ls) / 2);
    if (xf < 8) return;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        auto* d = b.getWritePointer (ch);
        for (int i = 0; i < xf; ++i)
        {
            const float t = (float) (i + 1) / (float) (xf + 1);
            const float fo = std::cos (t * juce::MathConstants<float>::halfPi);
            const float fi = std::sin (t * juce::MathConstants<float>::halfPi);
            const int dst = le - xf + 1 + i;       // tail of loop
            const int src = ls - xf + i;           // material leading into loop start (le -> ls is then continuous)
            d[dst] = d[dst] * fo + d[src] * fi;
        }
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
        for (auto& zj : *zs)
        {
            auto file = folder.getChildFile (zj.getProperty ("file", "").toString());
            std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (file));
            if (r == nullptr)
                continue;
            Zone z;
            const int start = (int) zj.getProperty ("start", 0);
            int ls = -1, le = -1;
            if (auto* loop = zj.getProperty ("loop", {}).getArray(); loop != nullptr && loop->size() == 2)
            {
                ls = (int) (*loop)[0];
                le = (int) (*loop)[1];
            }
            auto total = (int) r->lengthInSamples;
            int len = total - start;
            if (le > 0) len = juce::jmin (len, le - start + 1);
            const int end = (int) zj.getProperty ("end", 0);   // exclusive; 0 = to the end of the file
            const bool sliced = end > start && le < 0;
            if (sliced) len = juce::jmin (len, end - start);
            if (len <= 16)
                continue;
            z.data.setSize ((int) juce::jmin (2u, r->numChannels), len);
            r->read (&z.data, 0, len, start, true, z.data.getNumChannels() > 1);
            z.sampleRate = r->sampleRate;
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
                    if (f >= 0 && f < len && (z.slices.empty() || f > z.slices.back())) z.slices.push_back (f);
                }
            if (sliced || start > 0)
            {
                // short fades so slices cut from the middle of a recording never click
                const int fi = start > 0 ? juce::jmin (len / 4, (int) (r->sampleRate * 0.0008)) : 0;
                const int fo = sliced ? juce::jmin (len / 4, (int) (r->sampleRate * 0.004)) : 0;
                for (int ch = 0; ch < z.data.getNumChannels(); ++ch)
                {
                    auto* d = z.data.getWritePointer (ch);
                    for (int i = 0; i < fi; ++i) d[i] *= (float) i / (float) fi;
                    for (int i = 0; i < fo; ++i) d[len - 1 - i] *= (float) i / (float) fo;
                }
            }
            if (ls >= start && le > ls)
            {
                z.loopStart = ls - start;
                z.loopEnd = le - start;
                bakeCrossfade (z.data, z.loopStart, z.loopEnd, (int) zj.getProperty ("xfade", 0));
            }
            if (z.bpm > 0 && z.beats > 0) patch->hasLoops = true;
            patch->zones.push_back (std::move (z));
        }
    }
    return patch;
}
} // namespace soju
