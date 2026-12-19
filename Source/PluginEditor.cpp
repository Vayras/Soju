#include "PluginEditor.h"
#include <cmath>

namespace soju
{
// Pure matte-black minimal palette (Arturia MiniFreak V / Pigments inspired)
static const juce::Colour kBg        (0xff08080a);
static const juce::Colour kCard      (0xff17191f);
static const juce::Colour kWell      (0xff050507);
static const juce::Colour kLine      (0xff242831);
static const juce::Colour kLineHi    (0xff363c48);
static const juce::Colour kTextPri   (0xfff2f4f8);
static const juce::Colour kTextSec   (0xffb9c0cd);
static const juce::Colour kTextDim   (0xff838ca1);
static const juce::Colour kCyan      (0xff4cc9f0);

// Upper deck card rectangles (y = 54..258, h = 204)
static const juce::Rectangle<float> kEngineCard (14.0f, 54.0f, 292.0f, 204.0f);
static const juce::Rectangle<float> kFilterCard (316.0f, 54.0f, 244.0f, 204.0f);
static const juce::Rectangle<float> kAmpFxCard  (570.0f, 54.0f, 296.0f, 204.0f);
static const juce::Rectangle<float> kLowerCard  (14.0f, 268.0f, 852.0f, 238.0f);

static const juce::Rectangle<float> kWaveScope   (26.0f, 105.0f, 268.0f, 60.0f);
static const juce::Rectangle<float> kFilterScope (328.0f, 105.0f, 220.0f, 60.0f);

static const char* kTabNames[3] = { "Mod matrix", "Envelope, LFO & drive", "Arpeggiator" };

// Hit regions (full readable names, zero awkward abbreviations)
static inline juce::Rectangle<int> enginePill (int i)
{
    static constexpr int xs[5] = { 26, 89, 148, 199, 254 };
    static constexpr int ws[5] = { 58, 54,  46,  50,  40 };
    return { xs[i], 79, ws[i], 20 };
}
static inline juce::Rectangle<int> playDirPill (int i) { return { 118 + i * 59, 58, 57, 17 }; }
static inline juce::Rectangle<int> rootBadgeRect()     { return { 206, 109, 84, 17 }; }
static inline juce::Rectangle<int> rootMinusRect()     { return { 206, 109, 18, 17 }; }
static inline juce::Rectangle<int> rootPlusRect()      { return { 272, 109, 18, 17 }; }
static inline juce::Rectangle<int> ftypePill (int i)   { return { 328 + i * 75, 79, 70, 20 }; }
static inline juce::Rectangle<int> polyFiltPill (int i){ return { 446 + i * 52, 58, 50, 17 }; }
static inline juce::Rectangle<int> vmodePill (int i)
{
    static constexpr int xs[4] = { 580, 625, 670, 717 };
    static constexpr int ws[4] = {  42,  42,  44,  48 };
    return { xs[i], 79, ws[i], 20 };
}
static inline juce::Rectangle<int> octMinusRect()      { return { 778, 79, 22, 20 }; }
static inline juce::Rectangle<int> octPlusRect()       { return { 834, 79, 22, 20 }; }

static inline juce::Rectangle<int> tabRect (int i)     { return { 24 + i * 134, 272, 132, 30 }; }
static inline juce::Rectangle<int> collapseRect()      { return { 696, 276, 64, 24 }; }
static inline juce::Rectangle<int> clearMatRect()      { return { 616, 276, 72, 24 }; }
static inline juce::Rectangle<int> browseRect()      { return { 768, 276, 86, 24 }; }

// Mod tab (y = 314..496)
static inline juce::Rectangle<int> cmodePill (int i)   { return { 38 + i * 100, 336, 94, 22 }; }
static inline juce::Rectangle<float> cycScope()        { return { 38.0f, 366.0f, 294.0f, 44.0f }; }
static inline juce::Rectangle<int> lshapePill (int i)  { return { 366 + (i % 3) * 86, 336 + (i / 3) * 32, 82, 26 }; }
static inline juce::Rectangle<int> lsyncPill()         { return { 526, 418, 92, 24 }; }
static inline juce::Rectangle<int> dmodePill (int i)   { return { 654 + i * 64, 336, 60, 22 }; }
static inline juce::Rectangle<int> bendPill (int i)    { return { 702 + i * 50, 464, 44, 20 }; }

static juce::String midiNoteName (int n)
{
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int c = juce::jlimit (0, 127, n);
    return juce::String (names[c % 12]) + juce::String (c / 12 - 2);
}

// Arp tab (y = 314..496)
static inline juce::Rectangle<int> arpOnRect()         { return { 40, 342, 108, 28 }; }
static inline juce::Rectangle<int> arpHoldRect()       { return { 156, 342, 84, 28 }; }
static inline juce::Rectangle<int> arpOctMinus()       { return { 336, 342, 28, 28 }; }
static inline juce::Rectangle<int> arpOctPlus()        { return { 414, 342, 28, 28 }; }
static inline juce::Rectangle<int> arpModePill (int i) { return { 40 + i * 102, 404, 94, 26 }; }
static inline juce::Rectangle<int> arpRatePill (int i) { return { 40 + i * 68, 456, 62, 26 }; }
static inline juce::Rectangle<int> diceBtnRect()       { return { 750, 338, 86, 68 }; }

static void drawCard (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (kCard);
    g.fillRoundedRectangle (r, 6.0f);
}

static void drawWell (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (kWell);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (kLineHi);
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
}

static juce::Colour selectedText (juce::Colour fill)
{
    return fill.getPerceivedBrightness() > 0.49f ? kBg : kTextPri;
}

static void drawSegPill (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text,
                         bool active, juce::Colour accent, float fontSize = 8.8f)
{
    auto rf = r.toFloat();
    const auto selected = accent.interpolatedWith (kTextPri, 0.24f);
    g.setColour (active ? selected : kLine);
    g.fillRoundedRectangle (rf, 4.0f);
    g.setColour (active ? selectedText (selected) : kTextSec);
    g.setFont (juce::FontOptions (juce::jmax (9.4f, fontSize), juce::Font::bold));
    g.drawText (text, r, juce::Justification::centred);
}

static void drawLfoIcon (juce::Graphics& g, juce::Rectangle<float> box, int shape, juce::Colour col)
{
    juce::Path p;
    const float x0 = box.getX(), y0 = box.getY(), w = box.getWidth(), h = box.getHeight();
    const float my = y0 + h * 0.5f, amp = h * 0.36f;
    if (shape == 0)
    {
        for (int i = 0; i <= 20; ++i)
        {
            const float t = (float) i / 20.0f;
            const float px = x0 + t * w, py = my - std::sin (t * juce::MathConstants<float>::twoPi) * amp;
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
    }
    else if (shape == 1)
    {
        p.startNewSubPath (x0, my);
        p.lineTo (x0 + w * 0.25f, my - amp);
        p.lineTo (x0 + w * 0.75f, my + amp);
        p.lineTo (x0 + w, my);
    }
    else if (shape == 2)
    {
        p.startNewSubPath (x0, my + amp);
        p.lineTo (x0 + w * 0.5f, my - amp);
        p.lineTo (x0 + w * 0.5f, my + amp);
        p.lineTo (x0 + w, my - amp);
    }
    else if (shape == 3)
    {
        p.startNewSubPath (x0, my + amp);
        p.lineTo (x0, my - amp);
        p.lineTo (x0 + w * 0.5f, my - amp);
        p.lineTo (x0 + w * 0.5f, my + amp);
        p.lineTo (x0 + w, my + amp);
    }
    else if (shape == 4)
    {
        static const float sh[5] = { -0.8f, 0.7f, -0.2f, 0.9f, -0.5f };
        for (int i = 0; i < 5; ++i)
        {
            const float sx = x0 + (float) i * (w / 5.0f), sy = my - sh[i] * amp;
            if (i == 0) p.startNewSubPath (sx, sy); else p.lineTo (sx, sy);
            p.lineTo (sx + w / 5.0f, sy);
        }
    }
    else
    {
        p.startNewSubPath (x0, my + amp * 0.4f);
        p.cubicTo (x0 + w * 0.2f, my - amp * 1.1f, x0 + w * 0.4f, my + amp * 0.9f, x0 + w * 0.65f, my - amp * 0.6f);
        p.quadraticTo (x0 + w * 0.85f, my + amp * 0.2f, x0 + w, my - amp * 0.1f);
    }
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

static void drawDiceIcon (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour accent)
{
    const float sz = juce::jmin (box.getWidth(), box.getHeight());
    auto r = juce::Rectangle<float> (box.getCentreX() - sz * 0.5f, box.getCentreY() - sz * 0.5f, sz, sz);
    g.setColour (accent.withAlpha (0.14f));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (accent);
    g.drawRoundedRectangle (r.reduced (0.7f), 5.0f, 1.3f);
    const float d = sz * 0.16f, ox = sz * 0.25f;
    const auto c = r.getCentre();
    const juce::Point<float> pips[5] = { c, { c.x - ox, c.y - ox }, { c.x + ox, c.y - ox }, { c.x - ox, c.y + ox }, { c.x + ox, c.y + ox } };
    g.setColour (kTextPri);
    for (const auto& pt : pips) g.fillEllipse (pt.x - d * 0.5f, pt.y - d * 0.5f, d, d);
}

// ============================================================
// KnobLook — Minimal flat-matte Arturia encoder + live mod ring
// ============================================================
void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const auto c = r.getCentre();
    const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 2.5f;
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < -0.01
                      || s.getComponentID() == "mf_p2_bipolar"
                      || s.getComponentID() == "mf_p3_bipolar";
    const float midAng = 0.5f * (a0 + a1);
    const bool hot = s.isMouseOverOrDragging() || s.hasKeyboardFocus (false);

    // Subtle track arc
    juce::Path track;
    track.addCentredArc (c.x, c.y, R - 1.5f, R - 1.5f, 0.0f, a0, a1, true);
    g.setColour (kLineHi);
    g.strokePath (track, juce::PathStrokeType (2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Surgical value arc (bipolar center-zero supported)
    const float arcStart = bipolar ? juce::jmin (midAng, ang) : a0;
    const float arcEnd   = bipolar ? juce::jmax (midAng, ang) : ang;
    if (arcEnd - arcStart > 0.01f)
    {
        const juce::Colour arcCol = (bipolar && ang < midAng) ? kCyan : accent;
        juce::Path val;
        val.addCentredArc (c.x, c.y, R - 1.5f, R - 1.5f, 0.0f, arcStart, arcEnd, true);
        g.setColour (arcCol);
        g.strokePath (val, juce::PathStrokeType (hot ? 2.9f : 2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Live animated modulation ring (Pigments / Arturia style)
    const float modDelta = (float) s.getProperties().getWithDefault ("modDelta", 0.0f);
    if (std::abs (modDelta) > 0.008f)
    {
        const float modAng = juce::jlimit (a0, a1, ang + modDelta * (a1 - a0));
        const float ms = juce::jmin (ang, modAng), me = juce::jmax (ang, modAng);
        if (me - ms > 0.01f)
        {
            juce::Path mArc;
            mArc.addCentredArc (c.x, c.y, R + 1.8f, R + 1.8f, 0.0f, ms, me, true);
            g.setColour ((modDelta >= 0.0f ? accent : kCyan).withAlpha (0.85f));
            g.strokePath (mArc, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    const float rb = R - 4.5f;
    const auto cap = juce::Rectangle<float> (rb * 2.0f, rb * 2.0f).withCentre (c);
    g.setColour (kBg.withAlpha (0.8f));
    g.fillEllipse (cap.translated (0.0f, 1.5f));
    g.setGradientFill (juce::ColourGradient (hot ? kTextDim : kLineHi.brighter (0.14f),
                                             c.x, cap.getY(), kLine.darker (0.3f), c.x, cap.getBottom(), false));
    g.fillEllipse (cap);
    g.setColour (hot ? accent : kTextPri.withAlpha (0.14f));
    g.drawEllipse (cap.reduced (0.4f), 0.8f);

    // Crisp pointer line
    const auto dir = juce::Point<float> (std::sin (ang), -std::cos (ang));
    g.setColour (kTextPri);
    g.drawLine (juce::Line<float> (c + dir * (rb * 0.33f), c + dir * (rb - 1.0f)), 1.9f);
}

// ============================================================
// ModMatrixGrid — Dynamic-label Arturia 5x7 matrix
// ============================================================
static constexpr int kMatLabelW = 86, kMatHdrH = 24;

ModMatrixGrid::ModMatrixGrid (SojuProcessor& p) : proc (p)
{
    setOpaque (true);
    setRepaintsOnMouseActivity (true);
}

const char* ModMatrixGrid::destName (int dst) const noexcept
{
    if (dst >= 1 && dst <= 3)
        return kEngineParamNames[juce::jlimit (0, 4, engineIdx)][dst - 1];
    return kModDestNames[juce::jlimit (0, kModDests - 1, dst)];
}

bool ModMatrixGrid::hitCell (juce::Point<int> p, int& src, int& dst) const noexcept
{
    if (p.x < kMatLabelW || p.y < kMatHdrH) return false;
    const int cw = (getWidth() - kMatLabelW) / kModDests;
    const int ch = (getHeight() - kMatHdrH) / kModSources;
    if (cw <= 0 || ch <= 0) return false;
    dst = (p.x - kMatLabelW) / cw;
    src = (p.y - kMatHdrH) / ch;
    return src >= 0 && src < kModSources && dst >= 0 && dst < kModDests;
}

float ModMatrixGrid::getDepth (int src, int dst) const
{
    if (auto* p = proc.params.getRawParameterValue (SojuProcessor::modParamId (src, dst)))
        return p->load();
    return 0.0f;
}

void ModMatrixGrid::setDepth (int src, int dst, float val)
{
    val = juce::jlimit (-100.0f, 100.0f, val);
    if (auto* p = proc.params.getParameter (SojuProcessor::modParamId (src, dst)))
        p->setValueNotifyingHost (p->convertTo0to1 (val));
    repaint();
}

void ModMatrixGrid::clearAll()
{
    for (int s = 0; s < kModSources; ++s)
        for (int d = 0; d < kModDests; ++d)
            setDepth (s, d, 0.0f);
}

juce::String ModMatrixGrid::readoutText() const
{
    const int s = dragSrc >= 0 ? dragSrc : selSrc;
    const int d = dragDst >= 0 ? dragDst : selDst;
    if (s < 0 || d < 0) return "DRAG +/-100%  |  DBL-CLICK RESET";
    const float v = getDepth (s, d);
    return juce::String (kModSourceNames[s]) + " -> " + juce::String (destName (d)) + "  "
           + (v >= 0.0f ? "+" : "") + juce::String (v, 0) + "%";
}

void ModMatrixGrid::paint (juce::Graphics& g)
{
    g.fillAll (kCard);
    const int cw = (getWidth() - kMatLabelW) / kModDests;
    const int ch = (getHeight() - kMatHdrH) / kModSources;
    const int hiS = dragSrc >= 0 ? dragSrc : selSrc;
    const int hiD = dragDst >= 0 ? dragDst : selDst;

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    for (int d = 0; d < kModDests; ++d)
    {
        g.setColour (hiD == d ? accent : kTextSec);
        g.drawText (destName (d), kMatLabelW + d * cw, 0, cw, kMatHdrH, juce::Justification::centred);
    }

    for (int s = 0; s < kModSources; ++s)
    {
        const int y = kMatHdrH + s * ch;
        const float lvl = juce::jlimit (0.0f, 1.0f, std::abs (proc.getModSourceLevel (s)));

        g.setColour (accent.withAlpha (0.18f + lvl * 0.82f));
        g.fillEllipse (6.0f, (float) y + (float) ch * 0.5f - 3.0f, 6.0f, 6.0f);
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.setColour (hiS == s ? accent : kTextPri.withAlpha (0.85f));
        g.drawText (kModSourceNames[s], 18, y, kMatLabelW - 22, ch - 6, juce::Justification::centredLeft);

        g.setColour (kLine);
        g.fillRect (18.0f, (float) (y + ch - 8), 54.0f, 2.0f);
        if (lvl > 0.01f)
        {
            g.setColour (accent);
            g.fillRect (18.0f, (float) (y + ch - 8), 54.0f * lvl, 2.0f);
        }

        for (int d = 0; d < kModDests; ++d)
        {
            const int x = kMatLabelW + d * cw;
            auto cell = juce::Rectangle<float> ((float) x + 3.0f, (float) y + 2.5f, (float) cw - 6.0f, (float) ch - 5.0f);
            const bool isTarget = (s == hiS && d == hiD);
            const float depth = getDepth (s, d);
            const float mag = std::abs (depth) / 100.0f;
            const auto col = depth >= 0.0f ? accent : kCyan;

            g.setColour (isTarget ? juce::Colour (0xff191c24) : (mag > 0.005f ? col.withAlpha (0.08f) : kWell));
            g.fillRoundedRectangle (cell, 3.5f);
            if (isTarget)
            {
                g.setColour (accent);
                g.drawRoundedRectangle (cell.reduced (0.5f), 3.5f, 1.0f);
            }

            if (mag > 0.005f)
            {
                g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
                g.setColour (kTextPri);
                g.drawText ((depth >= 0.0f ? "+" : "") + juce::String (juce::roundToInt (depth)),
                            cell.toNearestInt().withTrimmedBottom (5), juce::Justification::centred);
                const float bw = (cell.getWidth() - 12.0f) * mag;
                g.setColour (col);
                g.fillRect (cell.getCentreX() - bw * 0.5f, cell.getBottom() - 4.0f, bw, 2.0f);
            }
            else
            {
                g.setColour (kTextDim.withAlpha (0.45f));
                g.fillEllipse (cell.getCentreX() - 1.2f, cell.getCentreY() - 1.2f, 2.4f, 2.4f);
            }
        }
    }
}

void ModMatrixGrid::mouseDown (const juce::MouseEvent& e)
{
    int s = -1, d = -1;
    if (hitCell (e.getPosition(), s, d))
    {
        dragSrc = selSrc = s; dragDst = selDst = d;
        dragStartY = e.y; dragStartVal = getDepth (s, d);
        repaint();
    }
}

void ModMatrixGrid::mouseDrag (const juce::MouseEvent& e)
{
    if (dragSrc < 0 || dragDst < 0) return;
    setDepth (dragSrc, dragDst, dragStartVal + (float) (dragStartY - e.y) * 1.4f);
}

void ModMatrixGrid::mouseUp (const juce::MouseEvent&) { dragSrc = dragDst = -1; repaint(); }

void ModMatrixGrid::mouseMove (const juce::MouseEvent& e)
{
    int s = -1, d = -1;
    if (! hitCell (e.getPosition(), s, d)) { s = d = -1; }
    if (s != selSrc || d != selDst) { selSrc = s; selDst = d; repaint(); }
}

void ModMatrixGrid::mouseExit (const juce::MouseEvent&)
{
    if (dragSrc < 0 && (selSrc != -1 || selDst != -1)) { selSrc = selDst = -1; repaint(); }
}

void ModMatrixGrid::mouseDoubleClick (const juce::MouseEvent& e)
{
    int s = -1, d = -1;
    if (hitCell (e.getPosition(), s, d)) setDepth (s, d, 0.0f);
}

void ModMatrixGrid::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    int s = -1, d = -1;
    if (hitCell (e.getPosition(), s, d)) setDepth (s, d, getDepth (s, d) + wheel.deltaY * 18.0f);
}

// ============================================================
// PresetBrowser — Inline search, favorites & user presets
// ============================================================
PresetBrowser::PresetBrowser (SojuProcessor& p, std::set<juce::String>& favorites)
    : proc (p), favs (favorites)
{
    setOpaque (true);

    search.setTextToShowWhenEmpty ("Search patches, categories, or user presets...", kTextDim);
    search.setColour (juce::TextEditor::backgroundColourId, kWell);
    search.setColour (juce::TextEditor::textColourId, kTextPri);
    search.setColour (juce::TextEditor::outlineColourId, kLineHi);
    search.setColour (juce::TextEditor::focusedOutlineColourId, accent);
    search.setFont (juce::FontOptions (11.5f));
    search.addListener (this);
    addAndMakeVisible (search);

    list.setModel (this);
    list.setRowHeight (24);
    list.setColour (juce::ListBox::backgroundColourId, kWell);
    addAndMakeVisible (list);
}

PresetBrowser::~PresetBrowser()
{
    search.removeListener (this);
    list.setModel (nullptr);
}

void PresetBrowser::setAccent (juce::Colour c)
{
    accent = c;
    search.setColour (juce::TextEditor::focusedOutlineColourId, accent);
    repaint();
    list.repaint();
}

void PresetBrowser::openWithFilter (int fm)
{
    if (savePromptMode) search.setText ({}, false);
    filterMode = juce::jlimit (0, 3, fm);
    savePromptMode = false;
    search.setTextToShowWhenEmpty ("Search patches, categories, or user presets...", kTextDim);
    if (filterMode == 1) ensureGlobalIndex();
    rebuild();
    if (search.isShowing()) search.grabKeyboardFocus();
    repaint();
}

void PresetBrowser::dismissFocus()
{
    if (savePromptMode) search.setText ({}, false);
    savePromptMode = false;
    search.setTextToShowWhenEmpty ("Search patches, categories, or user presets...", kTextDim);
    search.giveAwayKeyboardFocus();
}

void PresetBrowser::ensureGlobalIndex()
{
    if (globalIndexBuilt) return;
    globalIndex.clear();
    const auto& packs = proc.packFolders();
    for (int pi = 0; pi < (int) packs.size(); ++pi)
    {
        const auto& folder = packs[(size_t) pi];
        auto json = juce::JSON::parse (folder.getChildFile ("pack.json"));
        if (! json.isObject()) continue;
        const auto pName = folder.getFileName();
        if (auto* arr = json.getProperty ("patches", {}).getArray())
        {
            for (int i = 0; i < arr->size(); ++i)
            {
                const auto& pj = (*arr)[i];
                globalIndex.push_back ({ pName,
                                         pj.getProperty ("name", "Patch").toString(),
                                         pj.getProperty ("category", "").toString(),
                                         pi, i });
            }
        }
    }
    globalIndexBuilt = true;
}

void PresetBrowser::commitSavePreset()
{
    auto name = search.getText().trim();
    if (name.isEmpty())
        name = (proc.currentPatchName().isNotEmpty() ? proc.currentPatchName() : juce::String ("Custom")) + " Custom";
    proc.saveUserPreset (name);
    savePromptMode = false;
    search.clear();
    search.setTextToShowWhenEmpty ("Search patches, categories, or user presets...", kTextDim);
    filterMode = 3;
    rebuild();
    repaint();
}

void PresetBrowser::textEditorEscapeKeyPressed (juce::TextEditor&)
{
    if (savePromptMode)
    {
        savePromptMode = false;
        search.clear();
        search.setTextToShowWhenEmpty ("Search patches, categories, or user presets...", kTextDim);
        rebuild();
        repaint();
        return;
    }
    if (onDismiss) onDismiss();
}

void PresetBrowser::rebuild()
{
    rows.clear();
    const auto q = search.getText().trim().toLowerCase();

    if (filterMode == 3) // USER presets
    {
        for (const auto& f : proc.listUserPresets())
        {
            const auto nm = f.getFileNameWithoutExtension();
            if (q.isEmpty() || nm.toLowerCase().contains (q))
                rows.push_back ({ nm, "USER", {}, -1, -1, true, false, f });
        }
    }
    else if (filterMode == 1) // ALL packs (global search)
    {
        ensureGlobalIndex();
        for (const auto& gp : globalIndex)
        {
            const auto key = gp.packName + "::" + gp.patchName;
            const bool isF = favs.count (key) > 0;
            if (q.isEmpty()
                || gp.patchName.toLowerCase().contains (q)
                || gp.category.toLowerCase().contains (q)
                || gp.packName.toLowerCase().contains (q))
            {
                rows.push_back ({ gp.patchName, gp.category, gp.packName, gp.packIdx, gp.patchIdx, false, isF, {} });
            }
        }
    }
    else
    {
        const auto* curPack = proc.currentPack();
        const auto& packs = proc.packFolders();
        int curPackIdx = -1;
        for (int i = 0; i < (int) packs.size(); ++i)
            if (curPack != nullptr && packs[(size_t) i] == curPack->folder) { curPackIdx = i; break; }

        if (filterMode == 0 && curPack != nullptr) // PACK (current pack)
        {
            const auto pName = curPack->folder.getFileName();
            for (const auto& pi : curPack->patches)
            {
                const auto key = pName + "::" + pi.name;
                const bool isF = favs.count (key) > 0;
                if (q.isEmpty() || pi.name.toLowerCase().contains (q) || pi.category.toLowerCase().contains (q))
                    rows.push_back ({ pi.name, pi.category, pName, curPackIdx, pi.index, false, isF, {} });
            }
        }
        else if (filterMode == 2) // FAV across all packs
        {
            for (const auto& key : favs)
            {
                const int sep = key.indexOf ("::");
                if (sep <= 0) continue;
                const auto pName = key.substring (0, sep);
                const auto patchName = key.substring (sep + 2);
                if (q.isNotEmpty() && ! patchName.toLowerCase().contains (q) && ! pName.toLowerCase().contains (q))
                    continue;
                int pIdx = -1;
                for (int i = 0; i < (int) packs.size(); ++i)
                    if (packs[(size_t) i].getFileName() == pName) { pIdx = i; break; }
                rows.push_back ({ patchName, pName, pName, pIdx, -1, false, true, {} });
            }
        }
    }
    list.setVisible (! rows.empty());
    list.updateContent();
    repaint();
    list.repaint();
}

void PresetBrowser::paint (juce::Graphics& g)
{
    g.fillAll (kCard);
    g.setColour (kLine);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 1.0f);
    drawSegPill (g, packRect, "Pack",  filterMode == 0, accent, 8.4f);
    drawSegPill (g, allRect,  "All",   filterMode == 1, accent, 8.4f);
    drawSegPill (g, favRect,  juce::String::fromUTF8 ("\xe2\x98\x85 FAV"), filterMode == 2, accent, 8.4f);
    drawSegPill (g, userRect, "User",  filterMode == 3, accent, 8.4f);
    drawSegPill (g, saveRect, savePromptMode ? "Confirm" : "Save as...", savePromptMode, accent, 8.4f);
    drawSegPill (g, closeRect,"Close", false, accent, 8.4f);
    g.setColour (kLine);
    g.fillRect (0, 38, getWidth(), 1);
    if (rows.empty())
    {
        const juce::String message = search.getText().isNotEmpty() && ! savePromptMode ? "No matches. Try a shorter search."
            : filterMode == 2 ? "Star a preset to see it here."
            : filterMode == 3 ? "Save your current sound to see it here." : "No presets in this pack.";
        g.setFont (juce::FontOptions (13.0f));
        g.setColour (kTextSec);
        g.drawText (message, getLocalBounds().withTrimmedTop (38), juce::Justification::centred);
    }
}

void PresetBrowser::resized()
{
    search.setBounds (230, 8, 458, 24);
    list.setBounds (10, 44, getWidth() - 20, getHeight() - 52);
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) rows.size()) return;
    const auto& e = rows[(size_t) row];
    g.fillAll (selected ? accent.withAlpha (0.16f) : (row % 2 == 0 ? kWell : juce::Colour (0xff090a0e)));
    if (e.isUser)
    {
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (kTextPri);
        g.drawText (e.label, 14, 0, w - 120, h, juce::Justification::centredLeft);
        g.setFont (juce::FontOptions (8.8f, juce::Font::bold));
        g.setColour (accent.withAlpha (0.8f));
        g.drawText ("USER", w - 96, 0, 56, h, juce::Justification::centredRight);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.setColour (kTextDim);
        g.drawText (juce::String::fromUTF8 ("\xc3\x97"), w - 30, 0, 24, h, juce::Justification::centred);
        return;
    }
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.setColour (e.isFav ? accent : kTextDim);
    g.drawText (e.isFav ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"), 8, 0, 20, h, juce::Justification::centred);
    g.setColour (kTextPri);
    g.drawText (e.label, 32, 0, w - 410, h, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (10.5f));
    g.setColour (kTextSec);
    if (filterMode == 1)
        g.drawText (e.category, w - 365, 0, 160, h, juce::Justification::centredLeft);
    g.drawText (filterMode == 0 ? e.category : e.packName, w - 200, 0, 184, h, juce::Justification::centredRight);
}

void PresetBrowser::listBoxItemClicked (int row, const juce::MouseEvent& me)
{
    if (row < 0 || row >= (int) rows.size()) return;
    auto e = rows[(size_t) row];

    if (e.isUser)
    {
        if (me.x >= list.getWidth() - 34)
        {
            e.userFile.deleteFile();
            rebuild();
            return;
        }
        proc.loadUserPreset (e.userFile);
        if (onDismiss) onDismiss();
        return;
    }

    // Clicking star column toggles favorite even when category is empty
    if (me.x < 28 && e.packName.isNotEmpty())
    {
        const auto key = e.packName + "::" + e.label;
        if (favs.count (key)) favs.erase (key); else favs.insert (key);
        if (onFavoritesChanged) onFavoritesChanged();
        rebuild();
        return;
    }

    if (filterMode == 1 && e.packIdx >= 0 && e.patchIdx >= 0)
    {
        proc.selectPack (e.packIdx, e.patchIdx, true);
    }
    else if (filterMode == 2 && e.packIdx >= 0)
    {
        // Resolve patch index by name in target pack
        const auto& packs = proc.packFolders();
        if (auto pk = Pack::open (packs[(size_t) e.packIdx]))
        {
            for (const auto& pi : pk->patches)
                if (pi.name == e.label) { proc.selectPack (e.packIdx, pi.index, true); break; }
        }
    }
    else if (e.patchIdx >= 0)
    {
        proc.selectPatch (e.patchIdx, true);
    }
    if (onDismiss) onDismiss();
}

void PresetBrowser::mouseUp (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    if (savePromptMode && (packRect.contains (p) || allRect.contains (p) || favRect.contains (p) || userRect.contains (p)))
        textEditorEscapeKeyPressed (search);
    if (packRect.contains (p))  { savePromptMode = false; filterMode = 0; rebuild(); repaint(); return; }
    if (allRect.contains (p))   { savePromptMode = false; filterMode = 1; rebuild(); repaint(); return; }
    if (favRect.contains (p))   { savePromptMode = false; filterMode = 2; rebuild(); repaint(); return; }
    if (userRect.contains (p))  { savePromptMode = false; filterMode = 3; rebuild(); repaint(); return; }
    if (closeRect.contains (p)) { if (onDismiss) onDismiss(); return; }
    if (saveRect.contains (p))
    {
        if (savePromptMode)
        {
            commitSavePreset();
        }
        else
        {
            savePromptMode = true;
            const auto defName = (proc.currentPatchName().isNotEmpty() ? proc.currentPatchName() : juce::String ("Custom")) + " Custom";
            search.setText (defName, false);
            search.setTextToShowWhenEmpty ("Type preset name and press Enter...", kTextDim);
            search.selectAll();
            search.grabKeyboardFocus();
            repaint();
        }
    }
}

bool PresetBrowser::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        if (onDismiss) onDismiss();
        return true;
    }
    return false;
}

// ============================================================
// Panel — Always-open black minimal Arturia layout (880 x 520)
// ============================================================
void Panel::setupKnob (juce::Slider& s, const char* paramId, double defaultVal, bool alwaysVisible)
{
    if (auto* param = proc.params.getParameter (paramId)) s.setName (param->getName (64));
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setMouseDragSensitivity (200);
    s.setVelocityBasedMode (false);
    s.setDoubleClickReturnValue (true, defaultVal);
    s.setLookAndFeel (&look);
    s.setPopupDisplayEnabled (false, false, nullptr);
    s.onValueChange = [this] { repaint(); };
    if (alwaysVisible) addAndMakeVisible (s);
    else addChildComponent (s);
    attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, paramId, s));
}

Panel::Panel (SojuProcessor& p) : proc (p), matrixGrid (p), presetBrowser (p, favorites)
{
    setOpaque (true);
    loadFavorites();

    setupKnob (kP1, "mf_p1", 0.0, true);
    setupKnob (kP2, "mf_p2", 50.0, true);
    setupKnob (kP3, "mf_p3", 50.0, true);

    setupKnob (kTone, "tone", 100.0, true);
    setupKnob (kRes, "mf_res", 0.0, true);
    setupKnob (kFEnv, "mf_fenv", 0.0, true);
    setupKnob (kKeyTrk, "mf_keytrk", 0.0, true);

    setupKnob (kAttack, "attack", 0.0, true);
    setupKnob (kDecay, "decay", 50.0, true);
    setupKnob (kSustain, "sustain", 100.0, true);
    setupKnob (kRelease, "release", 30.0, true);
    setupKnob (kMotion, "motion", 0.0, true);
    setupKnob (kEcho, "echo", 0.0, true);
    setupKnob (kSpace, "space", 20.0, true);

    setupKnob (kCRise, "mf_crise", 15.0, false);
    setupKnob (kCFall, "mf_cfall", 45.0, false);
    setupKnob (kCShape, "mf_cshape", 50.0, false);
    setupKnob (kCAmt, "mf_camt", 100.0, false);
    setupKnob (kLRate, "mf_lrate", 35.0, false);
    setupKnob (kDrive, "mf_drive", 0.0, false);
    setupKnob (kGlide, "mf_glide", 0.0, false);
    setupKnob (kVolume, "volume", 0.0, true);
    setupKnob (kArpGate, "mf_agate", 60.0, false);
    setupKnob (kArpSpice, "mf_aspice", 0.0, false);

    addChildComponent (matrixGrid);

    presetBrowser.onDismiss = [this]
    {
        browserOpen = false;
        presetBrowser.dismissFocus();
        updateTabVisibility();
    };
    presetBrowser.onFavoritesChanged = [this] { saveFavorites(); repaint (favArea.expanded (2)); };
    addChildComponent (presetBrowser);

    setSize (W, compactH);
    updateTabVisibility();
    refresh();
    startTimerHz (25);
}

Panel::~Panel()
{
    stopTimer();
    attachments.clear();
    juce::Slider* all[] = {
        &kP1, &kP2, &kP3, &kTone, &kRes, &kFEnv, &kKeyTrk,
        &kAttack, &kDecay, &kSustain, &kRelease, &kMotion, &kEcho, &kSpace,
        &kCRise, &kCFall, &kCShape, &kCAmt, &kLRate,
        &kDrive, &kGlide, &kVolume, &kArpGate, &kArpSpice
    };
    for (auto* s : all) s->setLookAndFeel (nullptr);
}

void Panel::loadFavorites()
{
    favorites.clear();
    auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("soju_favorites.json");
    if (! f.existsAsFile()) return;
    auto parsed = juce::JSON::parse (f);
    if (auto* arr = parsed.getArray())
        for (const auto& item : *arr)
            favorites.insert (item.toString());
}

void Panel::saveFavorites() const
{
    juce::Array<juce::var> arr;
    for (const auto& k : favorites) arr.add (k);
    auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("soju_favorites.json");
    f.replaceWithText (juce::JSON::toString (juce::var (arr), false));
}

juce::String Panel::currentFavKey() const
{
    const auto* pk = proc.currentPack();
    const auto nm = proc.currentPatchName();
    if (! pk || nm.isEmpty() || proc.hasCustomSample()) return {};
    return pk->folder.getFileName() + "::" + nm;
}

bool Panel::isCurrentFavorite() const
{
    const auto k = currentFavKey();
    return k.isNotEmpty() && favorites.count (k) > 0;
}

void Panel::toggleCurrentFavorite()
{
    const auto k = currentFavKey();
    if (k.isEmpty()) return;
    if (favorites.count (k)) favorites.erase (k); else favorites.insert (k);
    saveFavorites();
    repaint (favArea.expanded (2));
}

void Panel::refresh()
{
    if (auto* pk = proc.currentPack())
    {
        look.accent = pk->accent;
        matrixGrid.setAccent (pk->accent);
        presetBrowser.setAccent (pk->accent);
    }
    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    shownEngine = eng;
    matrixGrid.setEngineIndex (eng);
    kP2.setComponentID (eng == 0 ? "mf_p2_bipolar" : "");
    kP3.setComponentID (eng == 0 ? "mf_p3_bipolar" : "");
    hasWave = proc.getWaveformPreview (waveBins, waveLoopS, waveLoopE);
    repaint();
}

void Panel::setTabForTests (int tab)
{
    browserOpen = false;
    activeTab = juce::jlimit (-1, 2, tab);
    updateTabVisibility();
    refresh();
}

void Panel::setBrowserOpenForTests (bool open, int filterMode)
{
    browserOpen = open;
    if (open) presetBrowser.openWithFilter (filterMode);
    updateTabVisibility();
    refresh();
}

void Panel::toggleBrowser (int filterMode)
{
    if (browserOpen && presetBrowser.getFilterMode() == filterMode)
    {
        browserOpen = false;
        presetBrowser.dismissFocus();
        unfocusAllComponents();
    }
    else
    {
        browserOpen = true;
    }
    updateTabVisibility();
    if (browserOpen) presetBrowser.openWithFilter (filterMode);
}

void Panel::timerCallback()
{
    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    if (eng != shownEngine)
    {
        shownEngine = eng;
        matrixGrid.setEngineIndex (eng);
        kP2.setComponentID (eng == 0 ? "mf_p2_bipolar" : "");
        kP3.setComponentID (eng == 0 ? "mf_p3_bipolar" : "");
        repaint (kEngineCard.toNearestInt().expanded (2));
    }

    auto nm = proc.currentPatchName() + (proc.isLoading() ? "*" : "");
    if (nm != shownName) { shownName = nm; refresh(); }

    const float t = proc.tempo();
    if (std::abs (t - shownTempo) > 0.05f || proc.syncOn() != shownSync || proc.patchHasLoops() != shownLoops)
    {
        shownTempo = t; shownSync = proc.syncOn(); shownLoops = proc.patchHasLoops();
        repaint (syncArea.expanded (2));
    }

    const float pL = proc.getPeakL(), pR = proc.getPeakR();
    const int vc = proc.getActiveVoiceCount();
    if (std::abs (pL - shownPeakL) > 0.008f || std::abs (pR - shownPeakR) > 0.008f || vc != shownVoices)
    {
        shownPeakL = pL; shownPeakR = pR; shownVoices = vc;
        repaint (meterArea.expanded (2));
    }

    // Update live modulation rings on knobs
    bool destChanged = false;
    for (int d = 0; d < kModDests; ++d)
    {
        const float v = proc.getModDestOffset (d);
        if (std::abs (v - shownModDest[d]) > 0.008f)
        {
            shownModDest[d] = v;
            destChanged = true;
        }
    }
    if (destChanged)
    {
        kP1.getProperties().set ("modDelta", shownModDest[1]); kP1.repaint();
        kP2.getProperties().set ("modDelta", shownModDest[2]); kP2.repaint();
        kP3.getProperties().set ("modDelta", shownModDest[3]); kP3.repaint();
        kTone.getProperties().set ("modDelta", shownModDest[4] * 0.65f); kTone.repaint();
        kRes.getProperties().set ("modDelta", shownModDest[5]); kRes.repaint();
        kMotion.getProperties().set ("modDelta", shownModDest[6] * 0.5f); kMotion.repaint();
        kEcho.getProperties().set ("modDelta", shownModDest[6] * 0.4f); kEcho.repaint();
        kSpace.getProperties().set ("modDelta", shownModDest[6] * 0.5f); kSpace.repaint();
    }

    bool modChanged = false;
    for (int s = 0; s < kModSources; ++s)
    {
        const float lv = proc.getModSourceLevel (s);
        if (std::abs (lv - shownModLvl[s]) > 0.008f) { shownModLvl[s] = lv; modChanged = true; }
    }

    if (vc > 0)
    {
        animPhase += 0.045f;
        if (animPhase > 1000.0f) animPhase = 0.0f;
        repaint (kWaveScope.toNearestInt().expanded (1));
    }

    if (! browserOpen)
    {
        if (activeTab == 0 && modChanged)
            matrixGrid.repaint();
        else if (activeTab == 1 && modChanged)
        {
            repaint (cycScope().toNearestInt().expanded (2));
            repaint (366, 452, 260, 30);
        }
        else if (activeTab == 2)
        {
            const int st = proc.getArpStep();
            if (st != shownArpStep)
            {
                shownArpStep = st;
                repaint (488, 434, 352, 54);
            }
        }
    }
}

void Panel::updateTabVisibility()
{
    const int height = browserOpen || activeTab >= 0 ? H : compactH;
    if (height != getHeight())
    {
        setSize (W, height);
        if (onHeightChanged) onHeightChanged (height);
    }
    presetBrowser.setVisible (browserOpen);
    matrixGrid.setVisible (! browserOpen && activeTab == 0);

    const bool m = (! browserOpen && activeTab == 1);
    kCRise.setVisible (m); kCFall.setVisible (m); kCShape.setVisible (m); kCAmt.setVisible (m);
    kLRate.setVisible (m); kDrive.setVisible (m); kGlide.setVisible (m);

    const bool a = (! browserOpen && activeTab == 2);
    kArpGate.setVisible (a); kArpSpice.setVisible (a);
    repaint();
}

void Panel::resized()
{
    // Upper deck knobs aligned on one crisp horizontal line
    kP1.setBounds (43, 169, 58, 58);
    kP2.setBounds (131, 169, 58, 58);
    kP3.setBounds (219, 169, 58, 58);

    kTone.setBounds (323, 173, 54, 54);
    kRes.setBounds (381, 173, 54, 54);
    kFEnv.setBounds (439, 173, 54, 54);
    kKeyTrk.setBounds (497, 173, 54, 54);

    // Card 3: Row 1 AMP ADSR (4 knobs), Row 2 FX and output (4 knobs)
    kAttack.setBounds (591, 104, 48, 48);
    kDecay.setBounds (659, 104, 48, 48);
    kSustain.setBounds (727, 104, 48, 48);
    kRelease.setBounds (795, 104, 48, 48);

    kVolume.setBounds (795, 183, 48, 48);
    kMotion.setBounds (591, 183, 48, 48);
    kEcho.setBounds (659, 183, 48, 48);
    kSpace.setBounds (727, 183, 48, 48);

    // Lower deck: Tab 0 Matrix & PresetBrowser overlay
    matrixGrid.setBounds (26, 308, 828, 188);
    presetBrowser.setBounds (14, 268, 852, 238);

    // Lower deck: Tab 1 Cyc Env (318w) | LFO (278w) | Perform & Drive (212w)
    kCRise.setBounds (40, 418, 52, 52);
    kCFall.setBounds (116, 418, 52, 52);
    kCShape.setBounds (192, 418, 52, 52);
    kCAmt.setBounds (268, 418, 52, 52);

    kLRate.setBounds (406, 408, 58, 58);

    kDrive.setBounds (677, 376, 48, 48);
    kGlide.setBounds (771, 376, 48, 48);

    // Lower deck: Tab 2 Arp & Spice
    kArpGate.setBounds (508, 340, 66, 66);
    kArpSpice.setBounds (620, 340, 66, 66);
}

// File drag-and-drop onto waveform scope
bool Panel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".flac")
            || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".aiff"))
            return true;
    return false;
}

void Panel::fileDragEnter (const juce::StringArray&, int, int) { fileDragOver = true; repaint (kWaveScope.toNearestInt().expanded (2)); }
void Panel::fileDragExit (const juce::StringArray&)            { fileDragOver = false; repaint (kWaveScope.toNearestInt().expanded (2)); }

void Panel::filesDropped (const juce::StringArray& files, int, int)
{
    fileDragOver = false;
    if (! files.isEmpty())
        proc.loadUserSample (juce::File (files[0]));
    repaint (kWaveScope.toNearestInt().expanded (2));
}

void Panel::setParamValue (const char* id, float val)
{
    if (auto* p = proc.params.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (val));
    repaint();
}

void Panel::setParamChoice (const char* id, int idx)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.params.getParameter (id)))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) idx));
    repaint();
}

int Panel::getParamChoice (const char* id) const
{
    if (auto* p = proc.params.getRawParameterValue (id))
        return (int) std::round (p->load());
    return 0;
}

void Panel::setParamInt (const char* id, int val)
{
    if (auto* p = dynamic_cast<juce::AudioParameterInt*> (proc.params.getParameter (id)))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) val));
    repaint();
}

int Panel::getParamInt (const char* id) const
{
    if (auto* p = proc.params.getRawParameterValue (id))
        return (int) std::round (p->load());
    return 0;
}

void Panel::toggleBoolParam (const char* id)
{
    if (auto* p = proc.params.getParameter (id))
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
    repaint();
}

bool Panel::getBoolParam (const char* id) const
{
    if (auto* p = proc.params.getRawParameterValue (id))
        return p->load() > 0.5f;
    return false;
}

juce::String Panel::toneText() const
{
    const float v = (float) kTone.getValue();
    const float hz = toneHz (v);
    return v >= 99.9f ? juce::String ("OPEN") : (hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz");
}

juce::String Panel::timeText (float sec) const
{
    return sec < 1.0f ? juce::String (juce::roundToInt (sec * 1000.0f)) + "ms" : juce::String (sec, 2) + "s";
}

void Panel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    paintHeader (g);
    paintUpperDeck (g);
    if (! browserOpen)
        paintLowerDeck (g);
}

void Panel::paintHeader (juce::Graphics& g)
{
    const auto* pk = proc.currentPack();
    const auto accent = look.accent;

    g.setColour (juce::Colour (0xff0c0d10));
    g.fillRect (0, 0, W, 46);
    g.setColour (kLine);
    g.fillRect (0, 45, W, 1);

    // Brand mark
    g.setColour (accent);
    g.fillEllipse (16.0f, 18.0f, 9.0f, 9.0f);
    g.setColour (kTextPri);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("soju", 29, 8, 50, 30, juce::Justification::centredLeft);

    // Group pack, patch navigation and favorite in a shared strip.
    g.setColour (kCard);
    g.fillRoundedRectangle (packArea.getUnion (favArea).withY (5).withHeight (36).toFloat(), 7.0f);
    g.setColour (kLineHi);
    g.fillRect (230, 12, 1, 22);

    if (hoverPack)
    {
        g.setColour (accent.withAlpha (0.7f));
        g.drawRoundedRectangle (packArea.toFloat().reduced (0.5f), 4.0f, 1.0f);
    }
    const juce::String packName = pk ? pk->name : juce::String ("No packs");
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.setColour (kTextPri);
    g.drawFittedText (packName, packArea.reduced (6, 0).withTrimmedRight (12), juce::Justification::centredLeft, 1);
    g.drawText (juce::String::fromUTF8 ("\xe2\x96\xbe"), packArea.withTrimmedLeft (packArea.getWidth() - 16), juce::Justification::centred);

    // Preset browser (< | OLED | >)
    auto drawArrow = [&] (juce::Rectangle<int> r, bool left)
    {
        const auto c = r.toFloat().getCentre();
        const float dx = left ? 2.0f : -2.0f;
        g.setColour (kTextPri);
        g.drawLine (c.x + dx, c.y - 4.0f, c.x - dx, c.y, 1.7f);
        g.drawLine (c.x - dx, c.y, c.x + dx, c.y + 4.0f, 1.7f);
    };
    drawArrow (prevArea, true);
    drawArrow (nextArea, false);


    if (hoverName || (browserOpen && presetBrowser.getFilterMode() != 3))
    {
        g.setColour (accent.withAlpha (0.75f));
        g.drawRoundedRectangle (nameArea.toFloat().reduced (0.5f), 4.0f, 1.0f);
    }
    const int idx = proc.currentPatchIndex();
    const juce::String cat = proc.hasCustomSample()
        ? juce::String ("USER SAMPLE")
        : ((pk && idx >= 0 && idx < (int) pk->patches.size()) ? pk->patches[(size_t) idx].category.toUpperCase() : juce::String());
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.setColour (accent);
    g.drawText (cat, nameArea.withHeight (12).translated (0, 2), juce::Justification::centred);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.setColour (kTextPri);
    auto nm = proc.currentPatchName();
    if (nm.isEmpty()) nm = "Search presets...";
    g.drawFittedText (nm, nameArea.withTrimmedTop (11).reduced (8, 0), juce::Justification::centred, 1);

    // Favorite star
    drawSegPill (g, favArea, isCurrentFavorite() ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"),
                 isCurrentFavorite(), accent, 11.0f);

    // A / B compare
    drawSegPill (g, abARect, "A", proc.currentAbSlot() == 0, accent, 8.8f);
    drawSegPill (g, abBRect, "B", proc.currentAbSlot() == 1, accent, 8.8f);

    // Sync / draggable internal BPM pill
    {
        const bool on = proc.syncOn();
        const bool loops = proc.patchHasLoops();

        if (hoverSync)
        {
            g.setColour (accent.withAlpha (0.6f));
            g.drawRoundedRectangle (syncArea.toFloat().reduced (0.5f), 4.0f, 1.0f);
        }
        g.setColour ((on ? accent : kTextDim).withAlpha (on ? (loops ? 1.0f : 0.7f) : 0.55f));
        g.fillEllipse ((float) syncArea.getX() + 8.0f, syncArea.toFloat().getCentreY() - 2.6f, 5.2f, 5.2f);
        g.setFont (juce::FontOptions (8.6f, juce::Font::bold));
        g.setColour (on ? kTextPri : kTextSec);
        juce::String t = on ? "SYNC " : "FREE ";
        t << juce::String (proc.tempo(), 1) << " BPM";
        g.drawText (t, syncArea.withTrimmedLeft (17), juce::Justification::centredLeft);
    }

    // User Presets button
    drawSegPill (g, userArea, "User", browserOpen && presetBrowser.getFilterMode() == 3, accent, 8.0f);

    paintMeter (g);
}

void Panel::paintMeter (juce::Graphics& g)
{
    auto m = meterArea.toFloat();
    drawWell (g, m);
    const auto accent = look.accent;
    const float pL = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.getPeakL()));
    const float pR = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.getPeakR()));
    const int segs = 10;
    const float sw = (m.getWidth() - 12.0f) / (float) segs;
    auto bar = [&] (float y, float lvl)
    {
        for (int i = 0; i < segs; ++i)
        {
            const bool lit = lvl >= (float) (i + 1) / (float) segs - 0.05f;
            const juce::Colour c = i >= 8 ? juce::Colour (0xffff5c5c) : (i >= 6 ? juce::Colour (0xffffc857) : accent);
            g.setColour (lit ? c : juce::Colour (0xff1a1d26));
            g.fillRect (m.getX() + 6.0f + (float) i * sw, y, sw - 1.5f, 3.5f);
        }
    };
    bar (m.getY() + 6.0f, pL);
    bar (m.getY() + 11.5f, pR);

    g.setFont (juce::FontOptions (7.6f, juce::Font::bold));
    const int vc = proc.getActiveVoiceCount();
    g.setColour (vc > 0 ? accent : kTextDim);
    g.drawText (juce::String (vc) + " / 32 VOX", m.toNearestInt().withTrimmedTop (17), juce::Justification::centred);
}

void Panel::paintWaveformScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawWell (g, r);
    const auto accent = look.accent;
    if (fileDragOver)
    {
        g.setColour (accent.withAlpha (0.20f));
        g.fillRoundedRectangle (r.reduced (1.0f), 4.0f);
        g.setColour (accent);
        g.drawRoundedRectangle (r.reduced (0.8f), 4.0f, 1.5f);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (kTextPri);
        g.drawText ("DROP WAV / FLAC / AIFF", r.toNearestInt(), juce::Justification::centred);
        return;
    }

    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    const float p1 = (float) kP1.getValue() / 100.0f;
    const float p2 = (float) kP2.getValue() / 100.0f;
    const float p3 = (float) kP3.getValue() / 100.0f;
    const float x0 = r.getX() + 6.0f, w = r.getWidth() - 12.0f;
    const float cy = r.getCentreY(), hh = r.getHeight() * 0.40f;

    if (eng == 0)
    {
        if (waveLoopS >= 0.0f && waveLoopE > waveLoopS)
        {
            const float lx = x0 + waveLoopS * w, lw = juce::jmax (3.0f, (waveLoopE - waveLoopS) * w);
            g.setColour (accent.withAlpha (0.14f));
            g.fillRect (lx, r.getY() + 2.0f, lw, r.getHeight() - 4.0f);
            g.setColour (accent.withAlpha (0.7f));
            g.fillRect (lx, r.getY() + 2.0f, 1.0f, r.getHeight() - 4.0f);
            g.fillRect (lx + lw, r.getY() + 2.0f, 1.0f, r.getHeight() - 4.0f);
        }
        if (p1 > 0.005f)
        {
            const float maxFrac = (waveLoopS > 0.0f) ? waveLoopS : 1.0f;
            const float sx = x0 + p1 * 0.75f * maxFrac * w;
            g.setColour (accent);
            g.fillRect (sx, r.getY() + 2.0f, 1.5f, r.getHeight() - 4.0f);
        }
    }
    else if (eng == 1)
    {
        const float sx = x0 + p1 * w, sw = juce::jmax (3.0f, juce::jlimit (0.01f, 1.0f, p2) * (1.0f - p1) * w);
        g.setColour (accent.withAlpha (0.16f));
        g.fillRect (sx, r.getY() + 2.0f, sw, r.getHeight() - 4.0f);
        g.setColour (accent);
        g.fillRect (sx, r.getY() + 2.0f, 1.2f, r.getHeight() - 4.0f);
        g.fillRect (sx + sw, r.getY() + 2.0f, 1.2f, r.getHeight() - 4.0f);
    }
    else if (eng >= 2)
    {
        const float cx = x0 + p1 * w;
        const float span = eng == 2 ? (0.05f + p2 * 0.22f) * w : (eng == 3 ? (0.06f + p3 * 0.34f) * w : (0.05f + p3 * 0.14f) * w);
        g.setColour (accent.withAlpha (0.13f));
        g.fillRect (juce::jmax (x0, cx - span * 0.5f), r.getY() + 2.0f, juce::jmin (w, span), r.getHeight() - 4.0f);
        const int dots = eng == 3 ? 6 : 4;
        for (int i = 0; i < dots; ++i)
        {
            const float ph = animPhase * (eng == 4 ? 2.5f : 1.0f) + (float) i * 1.8f;
            const float gx = juce::jlimit (x0 + 2.0f, x0 + w - 2.0f, cx + std::sin (ph) * span * 0.45f);
            const float gy = cy + std::cos (ph * 1.4f) * hh * 0.65f;
            g.setColour (accent.withAlpha (0.85f));
            g.fillEllipse (gx - 2.0f, gy - 2.0f, 4.0f, 4.0f);
        }
    }

    g.setColour (kLine);
    g.fillRect (x0, cy, w, 1.0f);

    const float bw = w / (float) Patch::kWaveBins;
    for (int i = 0; i < Patch::kWaveBins; ++i)
    {
        const float amp = hasWave ? waveBins[(size_t) i] : (0.15f + 0.12f * std::sin ((float) i * 0.25f));
        const float bh = juce::jmax (1.5f, amp * hh);
        g.setColour ((hasWave ? accent : kTextDim).withAlpha (hasWave ? 0.65f : 0.35f));
        g.fillRect (x0 + (float) i * bw, cy - bh, juce::jmax (1.0f, bw - 1.0f), bh * 2.0f);
    }

    const float pp = proc.getPlayPos();
    if (pp >= 0.0f)
    {
        const float px = x0 + juce::jlimit (0.0f, 1.0f, pp) * w;
        g.setColour (kTextPri);
        g.fillRect (px - 0.75f, r.getY() + 3.0f, 1.5f, r.getHeight() - 6.0f);
    }

    if (proc.hasCustomSample())
    {
        const auto br = rootBadgeRect();
        g.setColour (kBg.withAlpha (0.85f));
        g.fillRoundedRectangle (br.toFloat(), 3.0f);
        g.setColour (accent.withAlpha (0.75f));
        g.drawRoundedRectangle (br.toFloat().reduced (0.5f), 3.0f, 1.0f);
        g.setFont (juce::FontOptions (7.6f, juce::Font::bold));
        g.setColour (kTextSec);
        g.drawText ("-", rootMinusRect(), juce::Justification::centred);
        g.drawText ("+", rootPlusRect(), juce::Justification::centred);
        g.setColour (kTextPri);
        g.drawText ("RT " + midiNoteName (proc.getUserSampleRoot()), br.reduced (16, 0), juce::Justification::centred);
    }
}

void Panel::paintFilterScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawWell (g, r);
    const int ft = getParamChoice ("mf_ftype");
    const float cut01 = juce::jlimit (0.0f, 1.0f, (float) kTone.getValue() / 100.0f);
    const float res01 = juce::jlimit (0.0f, 1.0f, (float) kRes.getValue() / 100.0f);
    const float cx = 0.08f + cut01 * 0.84f;
    const float x0 = r.getX() + 6.0f, w = r.getWidth() - 12.0f;
    const float yBot = r.getBottom() - 7.0f, h = r.getHeight() - 14.0f;

    juce::Path curve, fill;
    g.setColour (kLine.withAlpha (0.55f));
    for (int i = 1; i < 8; ++i)
        g.drawVerticalLine (juce::roundToInt (x0 + w * (float) i / 8.0f), yBot - h, yBot);
    constexpr int N = 96;
    for (int i = 0; i <= N; ++i)
    {
        const float u = (float) i / (float) N;
        const float d = u - cx;
        const float peak = res01 * 0.65f * std::exp (-d * d / 0.0055f);
        float mag = 0.55f;
        if (ft == 0)      mag = (1.0f / (1.0f + std::exp (d * 20.0f))) * 0.60f + peak;
        else if (ft == 1) mag = std::exp (-d * d / (0.025f - res01 * 0.015f)) * (0.55f + res01 * 0.40f);
        else              mag = (1.0f / (1.0f + std::exp (-d * 20.0f))) * 0.60f + peak;
        mag = juce::jlimit (0.0f, 1.0f, mag);
        const float px = x0 + u * w, py = yBot - mag * h;
        if (i == 0) { curve.startNewSubPath (px, py); fill.startNewSubPath (px, yBot); }
        else        curve.lineTo (px, py);
        fill.lineTo (px, py);
    }
    fill.lineTo (x0 + w, yBot);
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (look.accent.withAlpha (0.48f), x0, yBot - h,
                                             look.accent.withAlpha (0.04f), x0, yBot, false));
    g.fillPath (fill);
    g.setColour (look.accent);
    g.strokePath (curve, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float handleY = yBot - h * (ft == 1 ? 0.55f + 0.4f * res01 : 0.30f + 0.65f * res01);
    const auto handle = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ x0 + cx * w, handleY });
    g.setColour (look.accent);
    g.fillEllipse (handle);
    g.setColour (kTextPri);
    g.fillEllipse (handle.reduced (1.6f));
}

void Panel::paintUpperDeck (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawCard (g, kEngineCard);
    drawCard (g, kFilterCard);
    drawCard (g, kAmpFxCard);

    auto label = [&] (const juce::Slider& knob, juce::String name, const juce::String& value)
    {
        const auto b = knob.getBounds();
        const int width = b.getCentreX() < 310 ? 84 : (b.getCentreX() < 570 ? 57 : 66);
        const int y = b.getBottom() - 3;
        const auto line = juce::Rectangle<int> (b.getCentreX() - width / 2, y, width, 13);
        name = name.substring (0, 1) + name.substring (1).toLowerCase();
        g.setFont (juce::FontOptions (10.4f, juce::Font::bold));
        g.setColour (kTextPri);
        g.drawText (name, line, juce::Justification::centred);
        g.setFont (juce::FontOptions (10.0f));
        g.setColour (knob.isMouseOverOrDragging() ? accent : kTextSec);
        g.drawText (value, line.translated (0, 12), juce::Justification::centred);
    };

    // Card 1: ENGINE + Play Direction (FWD | REV | P-P)
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (kTextPri);
    g.drawText ("Engine", 26, 59, 90, 15, juce::Justification::centredLeft);
    const int pdir = getParamChoice ("mf_playdir");
    static const char* dirN[3] = { "Forward", "Reverse", "Ping-pong" };
    for (int i = 0; i < 3; ++i) drawSegPill (g, playDirPill (i), dirN[i], pdir == i, accent, 9.6f);

    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    static const char* engN[5] = { "Classic", "Sample", "Scan", "Cloud", "Hit" };
    for (int i = 0; i < 5; ++i) drawSegPill (g, enginePill (i), engN[i], eng == i, accent, 10.2f);
    paintWaveformScope (g, kWaveScope);

    const float v1 = (float) kP1.getValue() / 100.0f;
    const float v2 = (float) kP2.getValue() / 100.0f;
    const float v3 = (float) kP3.getValue() / 100.0f;
    juce::String txt1 = juce::String (juce::roundToInt (v1 * 100.0f)) + "%";
    juce::String txt2, txt3;
    if (eng == 0)
    {
        const int ct = juce::roundToInt ((v2 - 0.5f) * 200.0f);
        txt2 = ct == 0 ? "0 ct" : ((ct > 0 ? "+" : "") + juce::String (ct) + " ct");
        const float tiltDb = (v3 - 0.5f) * 12.0f;
        txt3 = std::abs (tiltDb) < 0.1f ? juce::String ("FLAT") : ((tiltDb > 0.0f ? "+" : "") + juce::String (tiltDb, 1) + " dB");
    }
    else if (eng == 1) { txt2 = juce::String (juce::roundToInt (v2 * 100.0f)) + "%"; txt3 = v3 > 0.5f ? "LOOP" : "1-SHOT"; }
    else if (eng == 2) { txt2 = juce::String (juce::roundToInt (15.0f + v2 * 235.0f)) + " ms"; txt3 = juce::String (juce::roundToInt (v3 * 100.0f)) + "%"; }
    else if (eng == 3) { txt2 = juce::String (1.0f + v2 * 3.0f, 1) + "x"; txt3 = juce::String (juce::roundToInt (v3 * 100.0f)) + "%"; }
    else               { txt2 = juce::String (2.0f + v2 * 22.0f, 1) + " Hz"; txt3 = juce::String (juce::roundToInt (v3 * 100.0f)) + "%"; }

    label (kP1, kEngineParamNames[eng][0], txt1);
    label (kP2, kEngineParamNames[eng][1], txt2);
    label (kP3, kEngineParamNames[eng][2], txt3);

    // Card 2: FILTER + PARA/POLY toggle + KEY TRACK
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (kTextPri);
    g.drawText ("Filter", 328, 59, 110, 15, juce::Justification::centredLeft);
    const bool polyF = getBoolParam ("mf_polyfilt");
    drawSegPill (g, polyFiltPill (0), "Para", ! polyF, accent, 9.6f);
    drawSegPill (g, polyFiltPill (1), "Poly", polyF, accent, 9.6f);

    const int ft = getParamChoice ("mf_ftype");
    static const char* ftN[3] = { "Low pass", "Band pass", "High pass" };
    for (int i = 0; i < 3; ++i) drawSegPill (g, ftypePill (i), ftN[i], ft == i, accent, 10.2f);
    paintFilterScope (g, kFilterScope);
    label (kTone, "CUTOFF", toneText());
    label (kRes, "RESONANCE", juce::String (juce::roundToInt (kRes.getValue())) + "%");
    label (kFEnv, "ENV AMT", (kFEnv.getValue() >= 0.0 ? "+" : "") + juce::String (juce::roundToInt (kFEnv.getValue())) + "%");
    label (kKeyTrk, "KEY TRACK", juce::String (juce::roundToInt (kKeyTrk.getValue())) + "%");

    // Card 3: VOICE + 2-row AMP ADSR & MASTER FX
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (kTextPri);
    g.drawText ("Voice & envelope", 580, 59, 160, 15, juce::Justification::centredLeft);
    g.drawText ("Octave", 778, 59, 78, 15, juce::Justification::centred);
    const int vm = getParamChoice ("mf_vmode");
    static const char* vmN[4] = { "Poly", "Para", "Mono", "Unison" };
    for (int i = 0; i < 4; ++i) drawSegPill (g, vmodePill (i), vmN[i], vm == i, accent, 9.6f);
    drawSegPill (g, octMinusRect(), "-", false, accent, 10.5f);
    drawSegPill (g, octPlusRect(), "+", false, accent, 10.5f);
    const int oct = getParamInt ("mf_oct");
    g.setColour (kTextPri);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ((oct > 0 ? "+" : "") + juce::String (oct), 802, 79, 30, 20, juce::Justification::centred);

    label (kAttack, "ATTACK", timeText (attackSec ((float) kAttack.getValue())));
    label (kDecay, "DECAY", timeText (decaySec ((float) kDecay.getValue())));
    label (kSustain, "SUSTAIN", juce::String (juce::roundToInt (kSustain.getValue())) + "%");
    label (kRelease, "RELEASE", timeText (releaseSec ((float) kRelease.getValue())));

    g.setColour (kLine);
    g.fillRect (584, 178, 268, 1);
    g.fillRect (784, 189, 1, 56);
    const float db = (float) kVolume.getValue();
    label (kVolume, "VOLUME", std::abs (db) < 0.05f ? "0.0 dB" : ((db > 0.0f ? "+" : "") + juce::String (db, 1) + " dB"));
    label (kMotion, "MOTION", juce::String (juce::roundToInt (kMotion.getValue())) + "%");
    label (kEcho, "ECHO", juce::String (juce::roundToInt (kEcho.getValue())) + "%");
    label (kSpace, "SPACE", juce::String (juce::roundToInt (kSpace.getValue())) + "%");
}

void Panel::paintLowerDeck (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawCard (g, activeTab < 0 ? kLowerCard.withHeight (38.0f) : kLowerCard);

    for (int i = 0; i < 3; ++i)
    {
        auto tr = tabRect (i);
        const bool act = (activeTab == i);
        g.setColour (act ? kTextPri : kTextSec);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (kTabNames[i], tr, juce::Justification::centred);
        if (act)
        {
            g.setColour (accent);
            g.fillRect (tr.getX() + 20, tr.getBottom() - 2, tr.getWidth() - 40, 2);
        }
    }
    drawSegPill (g, browseRect(), "Browse presets", false, accent, 10.0f);
    if (activeTab < 0) return;

    drawSegPill (g, collapseRect(), "Collapse", false, accent, 10.0f);
    g.setColour (kLine);
    g.fillRect (14, 304, 852, 1);

    if (activeTab == 0) paintMatrixTab (g);
    else if (activeTab == 1) paintModTab (g);
    else paintArpTab (g);
}

void Panel::paintMatrixTab (juce::Graphics& g)
{
    g.setColour (kTextSec);
    g.setFont (juce::FontOptions (8.8f, juce::Font::bold));
    g.drawFittedText (matrixGrid.readoutText(), 432, 276, 176, 24, juce::Justification::centred, 1);
    drawSegPill (g, clearMatRect(), "Clear matrix", false, look.accent, 9.6f);
}

void Panel::paintCycEnvScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawWell (g, r);
    const float rise = (float) kCRise.getValue() / 100.0f;
    const float fall = (float) kCFall.getValue() / 100.0f;
    const float shape = (float) kCShape.getValue() / 100.0f;
    const float amt = (float) kCAmt.getValue() / 100.0f;
    const float split = juce::jlimit (0.12f, 0.88f, rise / juce::jmax (0.05f, rise + fall));
    const float expV = shape < 0.5f ? (1.0f + (0.5f - shape) * 4.0f) : (1.0f / (1.0f + (shape - 0.5f) * 4.0f));
    const float expF = (1.0f - shape) < 0.5f ? (1.0f + (0.5f - (1.0f - shape)) * 4.0f) : (1.0f / (1.0f + ((1.0f - shape) - 0.5f) * 4.0f));
    const float x0 = r.getX() + 8.0f, w = r.getWidth() - 18.0f;
    const float yBot = r.getBottom() - 6.0f, h = (r.getHeight() - 12.0f) * amt;

    juce::Path curve, fill;
    g.setColour (kLine.withAlpha (0.55f));
    for (int i = 1; i < 8; ++i)
        g.drawVerticalLine (juce::roundToInt (x0 + w * (float) i / 8.0f), yBot - h, yBot);
    constexpr int N = 96;
    for (int i = 0; i <= N; ++i)
    {
        const float u = (float) i / (float) N;
        const float val = u <= split ? std::pow (u / split, expV) : 1.0f - std::pow ((u - split) / (1.0f - split), expF);
        const float px = x0 + u * w, py = yBot - val * h;
        if (i == 0) { curve.startNewSubPath (px, py); fill.startNewSubPath (px, yBot); }
        else curve.lineTo (px, py);
        fill.lineTo (px, py);
    }
    fill.lineTo (x0 + w, yBot);
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (look.accent.withAlpha (0.48f), x0, yBot - h,
                                             look.accent.withAlpha (0.04f), x0, yBot, false));
    g.fillPath (fill);
    g.setColour (look.accent);
    g.strokePath (curve, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float live = juce::jlimit (0.0f, 1.0f, proc.getModSourceLevel (0));
    g.setColour (kLineHi);
    g.fillRect (r.getRight() - 6.0f, r.getY() + 5.0f, 2.5f, r.getHeight() - 10.0f);
    if (live > 0.01f)
    {
        const float bh = (r.getHeight() - 10.0f) * live;
        g.setColour (look.accent);
        g.fillRect (r.getRight() - 6.0f, r.getBottom() - 5.0f - bh, 2.5f, bh);
    }
}

void Panel::paintModTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawWell (g, { 26.0f, 314.0f, 318.0f, 182.0f });
    drawWell (g, { 354.0f, 314.0f, 278.0f, 182.0f });
    drawWell (g, { 642.0f, 314.0f, 212.0f, 182.0f });

    auto drawLbl = [&] (const juce::Slider& s, const char* lbl, const juce::String& val)
    {
        const auto b = s.getBounds();
        g.setFont (juce::FontOptions (9.6f, juce::Font::bold));
        g.setColour (kTextSec);
        g.drawText (lbl, b.getX() - 10, b.getBottom() + 1, b.getWidth() + 20, 11, juce::Justification::centred);
        g.setColour (kTextPri);
        g.drawText (val, b.getX() - 10, b.getBottom() + 12, b.getWidth() + 20, 11, juce::Justification::centred);
    };

    // Cycling Env
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (kTextSec);
    g.drawText ("Cycling envelope", 38, 320, 200, 12, juce::Justification::centredLeft);
    const int cm = getParamChoice ("mf_cmode");
    static const char* cmN[3] = { "ENV", "Run", "Loop" };
    for (int i = 0; i < 3; ++i) drawSegPill (g, cmodePill (i), cmN[i], cm == i, accent, 8.6f);
    paintCycEnvScope (g, cycScope());
    drawLbl (kCRise, "Rise", timeText (cycTimeSec ((float) kCRise.getValue() / 100.0f)));
    drawLbl (kCFall, "Fall", timeText (cycTimeSec ((float) kCFall.getValue() / 100.0f)));
    drawLbl (kCShape, "Shape", juce::String (juce::roundToInt (kCShape.getValue())) + "%");
    drawLbl (kCAmt, "Amount", juce::String (juce::roundToInt (kCAmt.getValue())) + "%");

    // LFO
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (kTextSec);
    g.drawText ("LFO", 366, 320, 180, 12, juce::Justification::centredLeft);
    const int ls = getParamChoice ("mf_lshape");
    static const char* lsN[6] = { "SIN", "TRI", "SAW", "SQR", "S&H", "RND" };
    for (int i = 0; i < 6; ++i)
    {
        auto br = lshapePill (i);
        const bool isAct = (ls == i);
        drawSegPill (g, br, {}, isAct, accent, 9.6f);
        drawLfoIcon (g, br.toFloat().reduced (23.0f, 7.0f).translated (0.0f, -4.0f), i, isAct ? selectedText (accent.interpolatedWith (kTextPri, 0.24f)) : kTextSec);
        g.setFont (juce::FontOptions (9.6f, juce::Font::bold));
        g.setColour (isAct ? selectedText (accent.interpolatedWith (kTextPri, 0.24f)) : kTextSec);
        g.drawText (lsN[i], br.withTrimmedTop (15), juce::Justification::centred);
    }
    const bool lsync = getBoolParam ("mf_lsync");
    drawSegPill (g, lsyncPill(), lsync ? "SYNC ON" : "FREE HZ", lsync, accent, 8.4f);
    const float lr = (float) kLRate.getValue() / 100.0f;
    drawLbl (kLRate, "Rate", lsync ? juce::String (kLfoSyncLabels[lfoSyncIndex (lr)]) : (juce::String (lfoRateHz (lr), 2) + " Hz"));

    const float lv = juce::jlimit (-1.0f, 1.0f, proc.getModSourceLevel (2));
    juce::Rectangle<float> lbar (526.0f, 456.0f, 92.0f, 6.0f);
    g.setColour (juce::Colour (0xff14161c));
    g.fillRoundedRectangle (lbar, 3.0f);
    const float bw = std::abs (lv) * (lbar.getWidth() * 0.46f);
    g.setColour (lv >= 0.0f ? accent : kCyan);
    g.fillRoundedRectangle (lv >= 0.0f ? lbar.getCentreX() : lbar.getCentreX() - bw, lbar.getY() + 1.0f, juce::jmax (2.0f, bw), 4.0f, 2.0f);
    g.setFont (juce::FontOptions (7.6f, juce::Font::bold));
    g.setColour (kTextDim);
    g.drawText ("LIVE OUT", 526, 465, 92, 11, juce::Justification::centred);

    // Perform & Drive (Warm / Fold / Crush + Drive / Glide)
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (kTextSec);
    g.drawText ("Perform & drive", 654, 320, 180, 12, juce::Justification::centredLeft);
    const int dm = getParamChoice ("mf_dmode");
    static const char* dmN[3] = { "Warm", "Fold", "Crush" };
    for (int i = 0; i < 3; ++i) drawSegPill (g, dmodePill (i), dmN[i], dm == i, accent, 9.6f);

    drawLbl (kDrive, "Drive", juce::String (juce::roundToInt (kDrive.getValue())) + "%");
    const float gs = glideTimeSec ((float) kGlide.getValue() / 100.0f);
    drawLbl (kGlide, "Glide", gs <= 0.001f ? juce::String ("OFF") : timeText (gs));

    g.setColour (kLine);
    g.fillRect (654, 456, 188, 1);
    g.setFont (juce::FontOptions (7.8f, juce::Font::bold));
    g.setColour (kTextSec);
    g.drawText ("Bend", 654, 464, 44, 20, juce::Justification::centredLeft);
    const int br = getParamChoice ("mf_bend");
    static const char* brN[3] = { "\xc2\xb1" "2", "\xc2\xb1" "7", "\xc2\xb1" "12" };
    for (int i = 0; i < 3; ++i) drawSegPill (g, bendPill (i), juce::String::fromUTF8 (brN[i]), br == i, accent, 9.6f);
}

void Panel::paintArpTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawWell (g, { 26.0f, 314.0f, 434.0f, 182.0f });
    drawWell (g, { 472.0f, 314.0f, 382.0f, 182.0f });

    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (kTextSec);
    g.drawText ("Arpeggiator", 40, 322, 200, 12, juce::Justification::centredLeft);
    g.drawText ("Spice & dice", 488, 322, 200, 12, juce::Justification::centredLeft);

    const bool arpOn = getBoolParam ("mf_arp");
    const bool holdOn = getBoolParam ("mf_ahold");
    drawSegPill (g, arpOnRect(), arpOn ? "ARP: ON" : "ARP: OFF", arpOn, accent, 9.6f);
    drawSegPill (g, arpHoldRect(), "Hold", holdOn, accent, 9.2f);

    g.setColour (kTextSec);
    g.setFont (juce::FontOptions (9.6f, juce::Font::bold));
    g.drawText ("Octaves", 336, 326, 106, 12, juce::Justification::centred);
    drawSegPill (g, arpOctMinus(), "-", false, accent, 11.5f);
    drawSegPill (g, arpOctPlus(), "+", false, accent, 11.5f);
    g.setColour (kTextPri);
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText (juce::String (getParamInt ("mf_aoct")), 368, 342, 42, 28, juce::Justification::centred);

    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (kTextSec);
    g.drawText ("Pattern mode", 40, 386, 180, 12, juce::Justification::centredLeft);
    const int am = getParamChoice ("mf_amode");
    static const char* amN[4] = { "Up", "Order", "Random", "Pattern" };
    for (int i = 0; i < 4; ++i) drawSegPill (g, arpModePill (i), amN[i], am == i, accent, 10.0f);

    g.setColour (kTextSec);
    g.drawText ("Tempo division", 40, 440, 180, 12, juce::Justification::centredLeft);
    const int ar = getParamChoice ("mf_arate");
    for (int i = 0; i < 6; ++i) drawSegPill (g, arpRatePill (i), kArpRateNames[i], ar == i, accent, 10.0f);

    auto drawLbl = [&] (const juce::Slider& s, const char* lbl, const juce::String& val)
    {
        const auto b = s.getBounds();
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.setColour (kTextSec);
        g.drawText (lbl, b.getX() - 10, b.getBottom() + 1, b.getWidth() + 20, 12, juce::Justification::centred);
        g.setColour (kTextPri);
        g.drawText (val, b.getX() - 10, b.getBottom() + 13, b.getWidth() + 20, 11, juce::Justification::centred);
    };
    drawLbl (kArpGate, "Gate", juce::String (juce::roundToInt (kArpGate.getValue())) + "%");
    drawLbl (kArpSpice, "Spice", juce::String (juce::roundToInt (kArpSpice.getValue())) + "%");

    auto dr = diceBtnRect().toFloat();
    g.setColour (accent.withAlpha (0.14f));
    g.fillRoundedRectangle (dr, 5.0f);
    g.setColour (accent);
    g.drawRoundedRectangle (dr.reduced (0.5f), 5.0f, 1.1f);
    drawDiceIcon (g, dr.withHeight (42.0f).translated (0.0f, 5.0f), accent);
    g.setFont (juce::FontOptions (8.6f, juce::Font::bold));
    g.setColour (kTextPri);
    g.drawText ("#" + juce::String (getParamInt ("mf_adice")), diceBtnRect().withTrimmedTop (48), juce::Justification::centred);

    const uint32_t seed = (uint32_t) juce::jlimit (0, 9999, getParamInt ("mf_adice"));
    const float spice = (float) kArpSpice.getValue() / 100.0f;
    const int step = proc.getArpStep() & 15;
    juce::Rectangle<float> strip (488.0f, 438.0f, 348.0f, 44.0f);
    drawWell (g, strip);
    const float sw = (strip.getWidth() - 14.0f) / 16.0f;
    for (int i = 0; i < 16; ++i)
    {
        const float hRest = (float) (hashStep (seed, (uint32_t) i, 1u) & 0xffffu) / 65535.0f;
        const float hVel  = (float) (hashStep (seed, (uint32_t) i, 3u) & 0xffffu) / 65535.0f;
        const bool muted = spice > 0.01f && hRest < spice * 0.30f;
        const float bh = muted ? 2.5f : (8.0f + (0.45f + (hVel - 0.5f) * spice * 0.8f) * 24.0f);
        const bool lit = arpOn && (i == step);
        g.setColour (lit ? kTextPri : (muted ? kLineHi : accent.withAlpha (0.62f)));
        g.fillRoundedRectangle (strip.getX() + 7.0f + (float) i * sw, strip.getBottom() - 6.0f - bh, sw - 2.6f, bh, 1.2f);
    }
}

void Panel::mouseMove (const juce::MouseEvent& e)
{
    auto p = e.getEventRelativeTo (this).getPosition();
    const bool scope = kWaveScope.contains (p.toFloat()) || kFilterScope.contains (p.toFloat());
    setMouseCursor (scope ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    const bool hn = nameArea.contains (p), hp = packArea.contains (p), hs = syncArea.contains (p);
    if (hn != hoverName || hp != hoverPack || hs != hoverSync)
    {
        hoverName = hn; hoverPack = hp; hoverSync = hs;
        repaint (0, 0, W, 46);
    }
}

void Panel::mouseExit (const juce::MouseEvent&)
{
    if (hoverName || hoverPack || hoverSync)
    {
        hoverName = hoverPack = hoverSync = false;
        repaint (0, 0, W, 46);
    }
}

void Panel::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent != this) return;
    const auto p = e.getPosition();
    dragTarget = DragTarget::None;
    dragStartPt = p;

    if (kWaveScope.contains (p.toFloat()) && ! (proc.hasCustomSample() && rootBadgeRect().contains (p)))
    {
        dragTarget = DragTarget::WaveScope;
        dragStartA = (float) kP1.getValue();
        dragStartB = (float) kP2.getValue();
    }
    else if (kFilterScope.contains (p.toFloat()))
    {
        dragTarget = DragTarget::FilterScope;
        dragStartA = (float) kTone.getValue();
        dragStartB = (float) kRes.getValue();
    }
    else if (syncArea.contains (p) && p.x >= syncArea.getX() + 52 && ! proc.tempoFromHost())
    {
        dragTarget = DragTarget::InternalBpm;
        dragStartA = proc.tempo();
    }
}

void Panel::mouseDrag (const juce::MouseEvent& e)
{
    if (dragTarget == DragTarget::None) return;
    const float dx = (float) (e.x - dragStartPt.x);
    const float dy = (float) (dragStartPt.y - e.y);

    if (dragTarget == DragTarget::WaveScope)
    {
        setParamValue ("mf_p1", juce::jlimit (0.0f, 100.0f, dragStartA + dx * 0.45f));
        setParamValue ("mf_p2", juce::jlimit (0.0f, 100.0f, dragStartB + dy * 0.8f));
    }
    else if (dragTarget == DragTarget::FilterScope)
    {
        setParamValue ("tone",   juce::jlimit (0.0f, 100.0f, dragStartA + dx * 0.55f));
        setParamValue ("mf_res", juce::jlimit (0.0f, 100.0f, dragStartB + dy * 1.1f));
    }
    else if (dragTarget == DragTarget::InternalBpm)
    {
        proc.setInternalBpm (dragStartA + dy * 0.5f);
        repaint (syncArea.expanded (2));
    }
}

void Panel::mouseUp (const juce::MouseEvent& e)
{
    if (e.eventComponent != this) return;
    const bool wasDragged = dragTarget != DragTarget::None && dragStartPt.getDistanceFrom (e.getPosition()) > 3;
    dragTarget = DragTarget::None;
    if (wasDragged) return;

    auto p = e.getPosition();

    // Header
    if (prevArea.contains (p)) { proc.stepPatch (-1); return; }
    if (nextArea.contains (p)) { proc.stepPatch (1); return; }
    if (nameArea.contains (p)) { toggleBrowser (0); return; }
    if (userArea.contains (p)) { toggleBrowser (3); return; }
    if (packArea.contains (p)) { showPackMenu(); return; }
    if (favArea.contains (p))  { toggleCurrentFavorite(); return; }
    if (abARect.contains (p))  { proc.switchAbSlot (0); refresh(); return; }
    if (abBRect.contains (p))  { proc.switchAbSlot (1); refresh(); return; }
    if (syncArea.contains (p)) { proc.toggleSync(); repaint (syncArea.expanded (2)); return; }

    // Upper deck buttons
    if (proc.hasCustomSample())
    {
        if (rootMinusRect().contains (p)) { proc.setUserSampleRoot (proc.getUserSampleRoot() - 1); repaint (kWaveScope.toNearestInt().expanded (2)); return; }
        if (rootPlusRect().contains (p))  { proc.setUserSampleRoot (proc.getUserSampleRoot() + 1); repaint (kWaveScope.toNearestInt().expanded (2)); return; }
    }
    for (int i = 0; i < 3; ++i) if (playDirPill (i).contains (p)) { setParamChoice ("mf_playdir", i); return; }
    for (int i = 0; i < 5; ++i) if (enginePill (i).contains (p))  { setParamChoice ("mf_engine", i); return; }
    if (polyFiltPill (0).contains (p)) { setParamValue ("mf_polyfilt", 0.0f); return; }
    if (polyFiltPill (1).contains (p)) { setParamValue ("mf_polyfilt", 1.0f); return; }
    for (int i = 0; i < 3; ++i) if (ftypePill (i).contains (p))   { setParamChoice ("mf_ftype", i); return; }
    for (int i = 0; i < 4; ++i) if (vmodePill (i).contains (p))   { setParamChoice ("mf_vmode", i); return; }
    if (octMinusRect().contains (p)) { setParamInt ("mf_oct", juce::jlimit (-2, 2, getParamInt ("mf_oct") - 1)); return; }
    if (octPlusRect().contains (p))  { setParamInt ("mf_oct", juce::jlimit (-2, 2, getParamInt ("mf_oct") + 1)); return; }

    if (browserOpen) return;

    if (browseRect().contains (p)) { toggleBrowser (0); return; }

    if (activeTab >= 0 && collapseRect().contains (p)) { activeTab = -1; updateTabVisibility(); return; }

    // Lower tabs
    for (int i = 0; i < 3; ++i) if (tabRect (i).contains (p)) { activeTab = activeTab == i ? -1 : i; updateTabVisibility(); return; }

    if (activeTab == 0)
    {
        if (clearMatRect().contains (p)) { matrixGrid.clearAll(); return; }
    }
    else if (activeTab == 1)
    {
        for (int i = 0; i < 3; ++i) if (cmodePill (i).contains (p))  { setParamChoice ("mf_cmode", i); return; }
        for (int i = 0; i < 6; ++i) if (lshapePill (i).contains (p)) { setParamChoice ("mf_lshape", i); return; }
        if (lsyncPill().contains (p)) { toggleBoolParam ("mf_lsync"); return; }
        for (int i = 0; i < 3; ++i) if (dmodePill (i).contains (p))  { setParamChoice ("mf_dmode", i); return; }
        for (int i = 0; i < 3; ++i) if (bendPill (i).contains (p))   { setParamChoice ("mf_bend", i); return; }
    }
    else if (activeTab == 2)
    {
        if (arpOnRect().contains (p))   { toggleBoolParam ("mf_arp"); return; }
        if (arpHoldRect().contains (p)) { toggleBoolParam ("mf_ahold"); return; }
        for (int i = 0; i < 4; ++i) if (arpModePill (i).contains (p)) { setParamChoice ("mf_amode", i); return; }
        for (int i = 0; i < 6; ++i) if (arpRatePill (i).contains (p)) { setParamChoice ("mf_arate", i); return; }
        if (arpOctMinus().contains (p)) { setParamInt ("mf_aoct", juce::jlimit (1, 4, getParamInt ("mf_aoct") - 1)); return; }
        if (arpOctPlus().contains (p))  { setParamInt ("mf_aoct", juce::jlimit (1, 4, getParamInt ("mf_aoct") + 1)); return; }
        if (diceBtnRect().contains (p)) { setParamInt ("mf_adice", (int) (xorshift32 (diceRng) % 9999u)); return; }
    }
}

void Panel::showPackMenu()
{
    proc.rescanPacks();
    juce::PopupMenu menu;
    const auto& packs = proc.packFolders();
    for (int i = 0; i < (int) packs.size(); ++i)
    {
        auto nm = packs[(size_t) i].getFileName();
        menu.addItem (i + 1, nm, true, proc.currentPack() && proc.currentPack()->folder == packs[(size_t) i]);
    }
    if (packs.empty()) menu.addItem (-1, "No packs found", false);
    menu.addSeparator();
    menu.addItem (10000, "Open packs folder");
    juce::Component::SafePointer<Panel> safeThis (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (packArea)),
                        [safeThis] (int r)
                        {
                            if (safeThis == nullptr) return;
                            if (r == 10000) defaultPacksFolder().revealToUser();
                            else if (r > 0)
                            {
                                safeThis->presetBrowser.invalidateGlobalIndex();
                                safeThis->proc.selectPack (r - 1, 0, true);
                            }
                        });
}

SojuEditor::SojuEditor (SojuProcessor& p) : AudioProcessorEditor (p), proc (p), panel (p)
{
    setOpaque (true);
    addAndMakeVisible (panel);
    proc.onPatchChanged = [this] { panel.refresh(); };
    setResizable (true, true);
    panel.onHeightChanged = [this] (int height) { fitPanel (height); };
    setSize (Panel::W * 5 / 4, Panel::compactH * 5 / 4);
    fitPanel (panel.getHeight());
}

void SojuEditor::fitPanel (int height)
{
    const int width = getWidth();
    setResizeLimits (Panel::W * 3 / 4, height * 3 / 4, Panel::W * 2, height * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) Panel::W / (double) height);
    setSize (width, juce::roundToInt ((double) width * height / Panel::W));
}

SojuEditor::~SojuEditor() { proc.onPatchChanged = nullptr; }

void SojuEditor::setTabForTests (int tab) { panel.setTabForTests (tab); }
void SojuEditor::setBrowserOpenForTests (bool open, int filterMode) { panel.setBrowserOpenForTests (open, filterMode); }

void SojuEditor::resized()
{
    const float s = juce::jmin ((float) getWidth() / (float) Panel::W, (float) getHeight() / (float) panel.getHeight());
    panel.setTransform (juce::AffineTransform::scale (s));
}
} // namespace soju
