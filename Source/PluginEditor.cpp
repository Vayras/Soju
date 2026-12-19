#include "PluginEditor.h"
#include <cmath>

namespace soju
{
static const char* kIds[6]      = { "tone", "attack", "release", "motion", "echo", "space" };
static const char* kNames[6]    = { "TONE", "ATTACK", "RELEASE", "MOTION", "ECHO", "SPACE" };
static const double kDefaults[6]= { 100.0, 0.0, 30.0, 0.0, 0.0, 20.0 };
static const int kMainKX[6]     = { 42, 169, 296, 434, 561, 688 };
static constexpr int kMainKN = 82, kMainKY = 102;

static const juce::Colour kCyan (0xff4cc9f0);
static const juce::Colour kOledBg (0xff06080c);
static const juce::Colour kCardBg (0xc812151c);
static const juce::Colour kCardBorder (0x1fffffff);

// Drawer geometry constants (y = 270..560)
static constexpr int kDrawerY = 270;
static constexpr int kTabY = 280, kTabH = 28;
static const char* kTabNames[4] = { "ENGINE", "FILTER & MOD", "MATRIX", "ARP" };

static inline juce::Rectangle<int> tabRect (int i)        { return { 20 + i * 116, kTabY, 108, kTabH }; }

// Engine tab geometry
static inline juce::Rectangle<int> engineBtnRect (int i)  { return { 34 + i * 72, 350, 66, 26 }; }
static inline juce::Rectangle<float> waveOledRect()       { return { 34.0f, 386.0f, 356.0f, 92.0f }; }
static inline juce::Rectangle<int> vmodeBtnRect (int i)   { return { 34 + i * 90, 504, 84, 26 }; }
static inline juce::Rectangle<int> octMinusRect()         { return { 624, 492, 30, 28 }; }
static inline juce::Rectangle<int> octPlusRect()          { return { 724, 492, 30, 28 }; }

// Filter & Mod tab geometry
static inline juce::Rectangle<int> ftypeBtnRect (int i)   { return { 34 + i * 60, 350, 54, 24 }; }
static inline juce::Rectangle<float> filterOledRect()     { return { 34.0f, 382.0f, 176.0f, 52.0f }; }
static inline juce::Rectangle<int> cmodeBtnRect (int i)   { return { 250 + i * 94, 350, 88, 24 }; }
static inline juce::Rectangle<float> cycOledRect()        { return { 250.0f, 382.0f, 280.0f, 52.0f }; }
static inline juce::Rectangle<int> lshapeBtnRect (int i)  { return { 570 + (i % 3) * 70, 350 + (i / 3) * 32, 64, 26 }; }
static inline juce::Rectangle<int> lsyncBtnRect()         { return { 686, 444, 86, 26 }; }

// Matrix tab geometry
static inline juce::Rectangle<int> matrixClearRect()      { return { 680, 326, 98, 22 }; }

// Arp tab geometry
static inline juce::Rectangle<int> arpOnRect()            { return { 34, 356, 108, 30 }; }
static inline juce::Rectangle<int> arpHoldRect()          { return { 150, 356, 86, 30 }; }
static inline juce::Rectangle<int> arpOctMinusRect()      { return { 324, 356, 30, 30 }; }
static inline juce::Rectangle<int> arpOctPlusRect()       { return { 398, 356, 30, 30 }; }
static inline juce::Rectangle<int> arpModeRect (int i)    { return { 34 + i * 100, 424, 92, 28 }; }
static inline juce::Rectangle<int> arpRateRect (int i)    { return { 34 + i * 66, 490, 60, 28 }; }
static inline juce::Rectangle<int> diceBtnRect()          { return { 682, 356, 88, 74 }; }

static void drawModuleCard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent, bool topAccent = false)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 8.0f);
    g.setColour (kCardBg);
    g.fillRoundedRectangle (r, 8.0f);
    // Subtle inner top bevel sheen
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.055f), r.getX(), r.getY(),
                                juce::Colours::white.withAlpha (0.0f), r.getX(), r.getY() + 28.0f, false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (r.withHeight (juce::jmin (28.0f, r.getHeight())), 8.0f);
    g.setColour (kCardBorder);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
    if (topAccent)
    {
        g.setColour (accent.withAlpha (0.55f));
        g.fillRoundedRectangle (r.getX() + 14.0f, r.getY(), 46.0f, 2.0f, 1.0f);
    }
}

static void drawOledFrame (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent)
{
    g.setColour (kOledBg);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (accent.withAlpha (0.06f));
    for (float y = r.getY() + 2.0f; y < r.getBottom() - 2.0f; y += 3.0f)
        g.fillRect (r.getX() + 2.0f, y, r.getWidth() - 4.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
}

static void drawPill (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text,
                      bool active, juce::Colour accent, float fontSize = 9.5f)
{
    auto rf = r.toFloat();
    if (active)
    {
        g.setColour (accent.withAlpha (0.16f));
        g.fillRoundedRectangle (rf.expanded (1.0f), 6.0f);
        g.setColour (accent.withAlpha (0.28f));
        g.fillRoundedRectangle (rf, 5.0f);
        g.setColour (accent.withAlpha (0.95f));
        g.drawRoundedRectangle (rf.reduced (0.5f), 5.0f, 1.1f);
        g.setColour (juce::Colours::white);
    }
    else
    {
        g.setColour (juce::Colour (0xff171a22));
        g.fillRoundedRectangle (rf, 5.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (rf.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (juce::Colour (0xbbc8d1e0));
    }
    g.setFont (juce::FontOptions (fontSize, juce::Font::bold));
    g.drawText (text, r, juce::Justification::centred);
}

static void drawLfoIcon (juce::Graphics& g, juce::Rectangle<float> box, int shape, juce::Colour col)
{
    juce::Path p;
    const float x0 = box.getX(), y0 = box.getY(), w = box.getWidth(), h = box.getHeight();
    const float my = y0 + h * 0.5f;
    const float amp = h * 0.36f;
    if (shape == 0) // Sine
    {
        for (int i = 0; i <= 24; ++i)
        {
            const float t = (float) i / 24.0f;
            const float px = x0 + t * w;
            const float py = my - std::sin (t * juce::MathConstants<float>::twoPi) * amp;
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
    }
    else if (shape == 1) // Triangle
    {
        p.startNewSubPath (x0, my);
        p.lineTo (x0 + w * 0.25f, my - amp);
        p.lineTo (x0 + w * 0.75f, my + amp);
        p.lineTo (x0 + w, my);
    }
    else if (shape == 2) // Saw
    {
        p.startNewSubPath (x0, my + amp);
        p.lineTo (x0 + w * 0.5f, my - amp);
        p.lineTo (x0 + w * 0.5f, my + amp);
        p.lineTo (x0 + w, my - amp);
    }
    else if (shape == 3) // Square
    {
        p.startNewSubPath (x0, my + amp);
        p.lineTo (x0, my - amp);
        p.lineTo (x0 + w * 0.5f, my - amp);
        p.lineTo (x0 + w * 0.5f, my + amp);
        p.lineTo (x0 + w, my + amp);
    }
    else if (shape == 4) // Sample & Hold
    {
        static const float sh[5] = { -0.8f, 0.7f, -0.2f, 0.9f, -0.5f };
        for (int i = 0; i < 5; ++i)
        {
            const float sx = x0 + (float) i * (w / 5.0f);
            const float sy = my - sh[i] * amp;
            if (i == 0) p.startNewSubPath (sx, sy); else p.lineTo (sx, sy);
            p.lineTo (sx + w / 5.0f, sy);
        }
    }
    else // Slew Random
    {
        p.startNewSubPath (x0, my + amp * 0.4f);
        p.cubicTo (x0 + w * 0.2f, my - amp * 1.1f, x0 + w * 0.4f, my + amp * 0.9f, x0 + w * 0.65f, my - amp * 0.6f);
        p.quadraticTo (x0 + w * 0.85f, my + amp * 0.2f, x0 + w, my - amp * 0.1f);
    }
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

static void drawDiceIcon (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour accent)
{
    const float sz = juce::jmin (box.getWidth(), box.getHeight());
    auto r = juce::Rectangle<float> (box.getCentreX() - sz * 0.5f, box.getCentreY() - sz * 0.5f, sz, sz);
    g.setColour (accent.withAlpha (0.14f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (accent.withAlpha (0.9f));
    g.drawRoundedRectangle (r.reduced (0.75f), 6.0f, 1.4f);
    const float d = sz * 0.16f;
    const float ox = sz * 0.25f;
    const auto c = r.getCentre();
    const juce::Point<float> pips[5] = {
        c,
        { c.x - ox, c.y - ox }, { c.x + ox, c.y - ox },
        { c.x - ox, c.y + ox }, { c.x + ox, c.y + ox }
    };
    g.setColour (juce::Colours::white);
    for (const auto& pt : pips)
        g.fillEllipse (pt.x - d * 0.5f, pt.y - d * 0.5f, d, d);
}

// ============================================================
// KnobLook — Machined hardware rotary with detents & bipolar arcs
// ============================================================
void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const auto c = r.getCentre();
    const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 3.5f;
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < -0.01;
    const float midAng = 0.5f * (a0 + a1);
    const bool hot = s.isMouseOverOrDragging();

    // 11 outer detent ticks
    for (int i = 0; i <= 10; ++i)
    {
        const float ti = (float) i / 10.0f;
        const float ta = a0 + ti * (a1 - a0);
        const auto dir = juce::Point<float> (std::sin (ta), -std::cos (ta));
        const float t0 = R + 2.0f;
        const float t1 = R + (i % 5 == 0 ? 5.2f : 4.0f);
        bool lit = false;
        if (bipolar) lit = (ti >= 0.5f && ti <= pos) || (ti <= 0.5f && ti >= pos) || i == 5;
        else lit = ti <= pos + 0.01f;
        const juce::Colour tc = lit ? (bipolar && ti < 0.5f ? kCyan : accent) : juce::Colours::white.withAlpha (0.16f);
        g.setColour (tc.withAlpha (lit ? 0.85f : 0.22f));
        g.drawLine (juce::Line<float> (c + dir * t0, c + dir * t1), i % 5 == 0 ? 1.5f : 1.0f);
    }

    // Track groove
    juce::Path track;
    track.addCentredArc (c.x, c.y, R - 2.0f, R - 2.0f, 0.0f, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.09f));
    g.strokePath (track, juce::PathStrokeType (R > 26.0f ? 3.4f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Value arc (unipolar or center-zero bipolar)
    const float arcStart = bipolar ? juce::jmin (midAng, ang) : a0;
    const float arcEnd   = bipolar ? juce::jmax (midAng, ang) : ang;
    if (arcEnd - arcStart > 0.01f)
    {
        const juce::Colour arcCol = (bipolar && ang < midAng) ? kCyan : accent;
        juce::Path val;
        val.addCentredArc (c.x, c.y, R - 2.0f, R - 2.0f, 0.0f, arcStart, arcEnd, true);
        g.setColour (arcCol.withAlpha (hot ? 0.26f : 0.14f));
        g.strokePath (val, juce::PathStrokeType (R > 26.0f ? 8.2f : 6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (arcCol);
        g.strokePath (val, juce::PathStrokeType (R > 26.0f ? 3.2f : 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Machined cap: shadow + beveled anodized ring + metallic top + specular sheen
    const float rb = juce::jmax (8.0f, R - (R > 26.0f ? 10.0f : 7.5f));
    g.setColour (juce::Colours::black.withAlpha (0.58f));
    g.fillEllipse (c.x - rb - 1.5f, c.y - rb + 2.2f, (rb + 1.5f) * 2.0f, (rb + 1.5f) * 2.0f);

    juce::ColourGradient ring (juce::Colour (0xff464b56), c.x, c.y - rb, juce::Colour (0xff12141a), c.x, c.y + rb, false);
    g.setGradientFill (ring);
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2.0f, rb * 2.0f);

    const float rt = rb - 2.2f;
    juce::ColourGradient top (juce::Colour (hot ? 0xff3b3f4a : 0xff30343e), c.x, c.y - rt, juce::Colour (0xff181a20), c.x, c.y + rt, false);
    g.setGradientFill (top);
    g.fillEllipse (c.x - rt, c.y - rt, rt * 2.0f, rt * 2.0f);

    // Subtle specular crescent highlight on top edge
    g.setColour (juce::Colours::white.withAlpha (hot ? 0.16f : 0.10f));
    g.drawEllipse (c.x - rt + 0.5f, c.y - rt + 0.5f, rt * 2.0f - 1.0f, rt * 2.0f - 1.0f, 1.0f);

    // Glowing indicator needle with accent tip
    const auto dir = juce::Point<float> (std::sin (ang), -std::cos (ang));
    const juce::Colour ptrCol = (bipolar && pos < 0.495f) ? kCyan : accent;
    g.setColour (juce::Colour (0xfff4f6fa));
    g.drawLine (juce::Line<float> (c + dir * (rt * 0.28f), c + dir * (rt - 3.0f)), R > 26.0f ? 2.4f : 1.9f);
    const auto tip = c + dir * (rt - 2.4f);
    g.setColour (ptrCol.withAlpha (hot ? 0.95f : 0.72f));
    g.fillEllipse (tip.x - 1.7f, tip.y - 1.7f, 3.4f, 3.4f);
}

// ============================================================
// ModMatrixGrid (5 sources x 7 destinations)
// ============================================================
static constexpr int kMatLabelW = 72, kMatHdrH = 26;

ModMatrixGrid::ModMatrixGrid (SojuProcessor& p) : proc (p)
{
    setRepaintsOnMouseActivity (true);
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
    if (s < 0 || d < 0) return "DRAG CELL +/-100%  |  DBL-CLICK RESET";
    const float v = getDepth (s, d);
    return juce::String (kModSourceNames[s]) + "  ->  " + juce::String (kModDestNames[d]) + "   "
           + (v >= 0.0f ? "+" : "") + juce::String (v, 0) + "%";
}

void ModMatrixGrid::paint (juce::Graphics& g)
{
    const int cw = (getWidth() - kMatLabelW) / kModDests;
    const int ch = (getHeight() - kMatHdrH) / kModSources;
    const int hiS = dragSrc >= 0 ? dragSrc : selSrc;
    const int hiD = dragDst >= 0 ? dragDst : selDst;

    // Column headers
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    for (int d = 0; d < kModDests; ++d)
    {
        const bool activeCol = (hiD == d);
        if (activeCol)
        {
            g.setColour (accent.withAlpha (0.06f));
            g.fillRoundedRectangle ((float) (kMatLabelW + d * cw + 2), 2.0f, (float) (cw - 4), (float) getHeight() - 4.0f, 5.0f);
        }
        g.setColour (activeCol ? accent : juce::Colours::white.withAlpha (0.58f));
        g.drawText (kModDestNames[d], kMatLabelW + d * cw, 0, cw, kMatHdrH, juce::Justification::centred);
    }

    // Row labels + live activity bars + cells
    for (int s = 0; s < kModSources; ++s)
    {
        const int y = kMatHdrH + s * ch;
        const bool activeRow = (hiS == s);
        if (activeRow)
        {
            g.setColour (accent.withAlpha (0.05f));
            g.fillRoundedRectangle (0.0f, (float) y + 1.0f, (float) getWidth(), (float) ch - 2.0f, 5.0f);
        }

        const float lvl = juce::jlimit (0.0f, 1.0f, std::abs (proc.getModSourceLevel (s)));
        // Live LED dot + mini bar
        g.setColour (accent.withAlpha (0.20f + lvl * 0.80f));
        g.fillEllipse (6.0f, (float) y + (float) ch * 0.5f - 3.5f, 7.0f, 7.0f);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (activeRow ? accent : juce::Colours::white.withAlpha (0.78f));
        g.drawText (kModSourceNames[s], 18, y, kMatLabelW - 22, ch - 6, juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (18.0f, (float) (y + ch - 8), 44.0f, 3.0f, 1.5f);
        if (lvl > 0.01f)
        {
            g.setColour (accent.withAlpha (0.85f));
            g.fillRoundedRectangle (18.0f, (float) (y + ch - 8), 44.0f * lvl, 3.0f, 1.5f);
        }

        for (int d = 0; d < kModDests; ++d)
        {
            const int x = kMatLabelW + d * cw;
            auto cell = juce::Rectangle<float> ((float) x + 3.0f, (float) y + 3.0f, (float) cw - 6.0f, (float) ch - 6.0f);
            const bool isTarget = (s == hiS && d == hiD);
            const float depth = getDepth (s, d);
            const float mag = std::abs (depth) / 100.0f;
            const auto col = depth >= 0.0f ? accent : kCyan;

            g.setColour (isTarget ? juce::Colour (0xff202430) : (mag > 0.005f ? col.withAlpha (0.07f) : juce::Colour (0xff0c0e14)));
            g.fillRoundedRectangle (cell, 4.5f);
            g.setColour (isTarget ? accent.withAlpha (0.9f) : (mag > 0.005f ? col.withAlpha (0.45f) : juce::Colours::white.withAlpha (0.07f)));
            g.drawRoundedRectangle (cell, 4.5f, isTarget ? 1.2f : 0.8f);

            if (mag > 0.005f)
            {
                const auto c = cell.getCentre();
                const float r = 2.6f + mag * 2.8f;
                const float dotY = cell.getY() + 7.5f;
                g.setColour (col.withAlpha (0.26f + lvl * 0.35f));
                g.fillEllipse (c.x - r - 2.0f, dotY - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);
                g.setColour (col);
                g.fillEllipse (c.x - r * 0.55f, dotY - r * 0.55f, r * 1.1f, r * 1.1f);
                // Crisp value text with clear vertical gap above bottom meter bar
                g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
                g.setColour (juce::Colours::white.withAlpha (0.94f));
                g.drawText ((depth >= 0.0f ? "+" : "") + juce::String (juce::roundToInt (depth)),
                            cell.toNearestInt().withTrimmedTop (9).withTrimmedBottom (6), juce::Justification::centred);
                // Bottom fill bar
                const float bw = (cell.getWidth() - 12.0f) * mag;
                g.setColour (col);
                g.fillRoundedRectangle (cell.getCentreX() - bw * 0.5f, cell.getBottom() - 4.0f, bw, 2.2f, 1.1f);
            }
            else
            {
                g.setColour (juce::Colours::white.withAlpha (0.14f));
                g.fillEllipse (cell.getCentreX() - 1.5f, cell.getCentreY() - 1.5f, 3.0f, 3.0f);
            }
        }
    }
}

void ModMatrixGrid::mouseDown (const juce::MouseEvent& e)
{
    int s = -1, d = -1;
    if (hitCell (e.getPosition(), s, d))
    {
        dragSrc = selSrc = s;
        dragDst = selDst = d;
        dragStartY = e.y;
        dragStartVal = getDepth (s, d);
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
// Panel
// ============================================================
void Panel::setupDrawerKnob (juce::Slider& s, const char* paramId, double defaultVal)
{
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setMouseDragSensitivity (200);
    s.setVelocityBasedMode (false);
    s.setDoubleClickReturnValue (true, defaultVal);
    s.setLookAndFeel (&look);
    s.setPopupDisplayEnabled (false, false, nullptr);
    s.onValueChange = [this] { repaint (0, kDrawerY, W, H_EXP - kDrawerY); };
    addChildComponent (s);
    attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, paramId, s));
}

Panel::Panel (SojuProcessor& p) : proc (p), matrixGrid (p)
{
    for (int i = 0; i < 6; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        k.setMouseDragSensitivity (220);
        k.setVelocityBasedMode (false);
        k.setDoubleClickReturnValue (true, kDefaults[i]);
        k.setLookAndFeel (&look);
        k.setPopupDisplayEnabled (false, false, nullptr);
        k.onDragStart = [this, i] { dragKnob = i; repaint(); };
        k.onDragEnd = [this] { dragKnob = -1; repaint(); };
        k.onValueChange = [this] { repaint (0, 180, W, 56); if (expanded && activeTab == 1) repaint (24, 378, 196, 60); };
        addAndMakeVisible (k);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, kIds[i], k));
        k.addMouseListener (this, false);
    }

    // Drawer knobs with double-click defaults
    setupDrawerKnob (kP1, "mf_p1", 0.0);
    setupDrawerKnob (kP2, "mf_p2", 50.0);
    setupDrawerKnob (kP3, "mf_p3", 50.0);
    setupDrawerKnob (kGlide, "mf_glide", 0.0);

    setupDrawerKnob (kRes, "mf_res", 0.0);
    setupDrawerKnob (kFEnv, "mf_fenv", 0.0);
    setupDrawerKnob (kCRise, "mf_crise", 15.0);
    setupDrawerKnob (kCFall, "mf_cfall", 45.0);
    setupDrawerKnob (kCShape, "mf_cshape", 50.0);
    setupDrawerKnob (kCAmt, "mf_camt", 100.0);
    setupDrawerKnob (kLRate, "mf_lrate", 35.0);

    setupDrawerKnob (kArpGate, "mf_agate", 60.0);
    setupDrawerKnob (kArpSpice, "mf_aspice", 0.0);

    addChildComponent (matrixGrid);

    setSize (W, H);
    updateDrawerVisibility();
    refresh();
    startTimerHz (25);
}

Panel::~Panel()
{
    stopTimer();
    attachments.clear();
    for (auto& k : knobs) k.setLookAndFeel (nullptr);
    juce::Slider* ds[] = { &kP1, &kP2, &kP3, &kGlide, &kRes, &kFEnv, &kCRise, &kCFall, &kCShape, &kCAmt, &kLRate, &kArpGate, &kArpSpice };
    for (auto* s : ds) s->setLookAndFeel (nullptr);
}

void Panel::refresh()
{
    if (auto* pk = proc.currentPack())
    {
        look.accent = pk->accent;
        matrixGrid.setAccent (pk->accent);
    }
    hasWave = proc.getWaveformPreview (waveBins, waveLoopS, waveLoopE);
    for (auto& k : knobs) k.repaint();
    repaint();
}

void Panel::setDrawerStateForTests (bool exp, int tab)
{
    expanded = exp;
    activeTab = juce::jlimit (0, 3, tab);
    setSize (W, currentHeight());
    updateDrawerVisibility();
    refresh();
}

void Panel::timerCallback()
{
    animPhase += 0.04f;
    if (animPhase > 1000.0f) animPhase = 0.0f;

    auto nm = proc.currentPatchName() + (proc.isLoading() ? "*" : "");
    if (nm != shownName) { shownName = nm; refresh(); }

    const float t = proc.tempoFromHost() ? proc.tempo() : 0.0f;
    if (std::abs (t - shownTempo) > 1e-3f || proc.syncOn() != shownSync || proc.patchHasLoops() != shownLoops)
    {
        shownTempo = t; shownSync = proc.syncOn(); shownLoops = proc.patchHasLoops();
        repaint (syncArea.expanded (4));
    }

    const float pL = proc.getPeakL(), pR = proc.getPeakR();
    const int vc = proc.getActiveVoiceCount();
    if (std::abs (pL - shownPeakL) > 0.006f || std::abs (pR - shownPeakR) > 0.006f || vc != shownVoices)
    {
        shownPeakL = pL; shownPeakR = pR; shownVoices = vc;
        repaint (meterArea.expanded (4));
    }

    if (expanded)
    {
        if (activeTab == 0 && (vc > 0 || getParamChoice ("mf_engine") >= 2))
            repaint (waveOledRect().toNearestInt().expanded (2));
        else if (activeTab == 1)
        {
            repaint (cycOledRect().toNearestInt().expanded (2));
            repaint (566, 480, 212, 48);
        }
        else if (activeTab == 2)
        {
            matrixGrid.repaint();
            repaint (490, kTabY - 2, 304, kTabH + 4);
        }
        else if (activeTab == 3)
        {
            repaint (468, 466, 316, 62);
            repaint (490, kTabY - 2, 304, kTabH + 4);
        }
    }
}

void Panel::updateDrawerVisibility()
{
    const bool e = expanded;
    kP1.setVisible (e && activeTab == 0);
    kP2.setVisible (e && activeTab == 0);
    kP3.setVisible (e && activeTab == 0);
    kGlide.setVisible (e && activeTab == 0);

    kRes.setVisible (e && activeTab == 1);
    kFEnv.setVisible (e && activeTab == 1);
    kCRise.setVisible (e && activeTab == 1);
    kCFall.setVisible (e && activeTab == 1);
    kCShape.setVisible (e && activeTab == 1);
    kCAmt.setVisible (e && activeTab == 1);
    kLRate.setVisible (e && activeTab == 1);

    matrixGrid.setVisible (e && activeTab == 2);

    kArpGate.setVisible (e && activeTab == 3);
    kArpSpice.setVisible (e && activeTab == 3);
    repaint();
}

void Panel::resized()
{
    for (int i = 0; i < 6; ++i)
        knobs[(size_t) i].setBounds (kMainKX[i], kMainKY, kMainKN, kMainKN);

    // Engine tab right card knobs
    kP1.setBounds (444, 348, 74, 74);
    kP2.setBounds (567, 348, 74, 74);
    kP3.setBounds (690, 348, 74, 74);
    kGlide.setBounds (444, 474, 56, 56);

    // Filter & Mod tab knobs
    kRes.setBounds (46, 448, 62, 62);
    kFEnv.setBounds (134, 448, 62, 62);

    kCRise.setBounds (250, 452, 56, 56);
    kCFall.setBounds (324, 452, 56, 56);
    kCShape.setBounds (398, 452, 56, 56);
    kCAmt.setBounds (472, 452, 56, 56);

    kLRate.setBounds (586, 424, 68, 68);

    // Matrix tab grid
    matrixGrid.setBounds (32, 354, 748, 178);

    // Arp tab right card knobs
    kArpGate.setBounds (486, 356, 72, 72);
    kArpSpice.setBounds (584, 356, 72, 72);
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

juce::String Panel::valueText (int i) const
{
    const float v = (float) knobs[(size_t) i].getValue();
    auto secs = [] (float s) { return s < 1.0f ? juce::String (juce::roundToInt (s * 1000)) + " ms" : juce::String (s, 2) + " s"; };
    switch (i)
    {
        case 0: { const float hz = toneHz (v); return v >= 99.9f ? juce::String ("OPEN") : hz >= 1000 ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }
        case 1: return secs (attackSec (v));
        case 2: return secs (releaseSec (v));
        default: return juce::String (juce::roundToInt (v)) + "%";
    }
}

void Panel::paintMeter (juce::Graphics& g)
{
    auto m = meterArea.toFloat();
    g.setColour (kOledBg);
    g.fillRoundedRectangle (m, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (m.reduced (0.5f), 5.0f, 1.0f);

    const auto accent = look.accent;
    const float pL = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.getPeakL()));
    const float pR = juce::jlimit (0.0f, 1.0f, std::sqrt (proc.getPeakR()));
    const int segs = 10;
    const float sw = (m.getWidth() - 16.0f) / (float) segs;

    auto drawBar = [&] (float y, float lvl)
    {
        for (int i = 0; i < segs; ++i)
        {
            const float thresh = (float) (i + 1) / (float) segs;
            const bool lit = lvl >= thresh - 0.05f;
            juce::Colour c = i >= 8 ? juce::Colour (0xffff5c5c) : (i >= 6 ? juce::Colour (0xffffc857) : accent);
            g.setColour (lit ? c : juce::Colours::white.withAlpha (0.08f));
            g.fillRoundedRectangle (m.getX() + 8.0f + (float) i * sw, y, sw - 1.5f, 4.5f, 1.0f);
        }
    };
    drawBar (m.getY() + 8.0f, pL);
    drawBar (m.getY() + 15.0f, pR);

    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    const int vc = proc.getActiveVoiceCount();
    g.setColour (vc > 0 ? accent : juce::Colours::white.withAlpha (0.38f));
    g.drawText (juce::String (vc) + " / 32 VOX", m.toNearestInt().withTrimmedTop (22), juce::Justification::centred);
}

void Panel::paint (juce::Graphics& g)
{
    const auto* pk = proc.currentPack();
    const auto accent = look.accent;

    // Top pack-skinned background
    if (pk != nullptr && pk->background.isValid())
        g.drawImage (pk->background, juce::Rectangle<float> (0.0f, 0.0f, (float) W, (float) H), juce::RectanglePlacement::fillDestination);
    else
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff151820), 0.0f, 0.0f, juce::Colour (0xff0b0c10), 0.0f, (float) H, false));
        g.fillRect (0, 0, W, H);
        juce::ColourGradient glow (accent.withAlpha (0.12f), (float) W * 0.5f, (float) kMainKY + (float) kMainKN * 0.55f,
                                   accent.withAlpha (0.0f), (float) W * 0.5f + (float) W * 0.55f, (float) kMainKY + (float) kMainKN * 0.55f, true);
        g.setGradientFill (glow);
        g.fillRect (0, 0, W, H);
    }

    // Subtle dark scrim so cards read sharply over any bright pack skin
    g.setColour (juce::Colours::black.withAlpha (0.24f));
    g.fillRect (0, 0, W, H);

    // Header bar
    g.setColour (juce::Colour (0x880b0d12));
    g.fillRect (0, 0, W, 64);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (0, 63, W, 1);
    g.setColour (accent.withAlpha (0.9f));
    g.fillRect (0, 63, 92, 1);

    // Brand mark + glowing LED
    g.setColour (accent.withAlpha (0.30f));
    g.fillEllipse (18.0f, 23.0f, 16.0f, 16.0f);
    g.setColour (accent);
    g.fillEllipse (21.0f, 26.0f, 10.0f, 10.0f);
    g.setColour (juce::Colour (0xfff4f6fa));
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("soju", 36, 15, 56, 32, juce::Justification::centredLeft);

    // Pack selector pill
    {
        auto pr = packArea.toFloat();
        g.setColour (hoverPack ? juce::Colour (0xff1d212b) : juce::Colour (0xcc12151c));
        g.fillRoundedRectangle (pr, 6.0f);
        g.setColour (hoverPack ? accent.withAlpha (0.85f) : accent.withAlpha (0.35f));
        g.drawRoundedRectangle (pr.reduced (0.5f), 6.0f, 1.0f);
        const juce::String packName = pk ? pk->name.toUpperCase() : juce::String ("NO PACKS");
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (hoverPack ? juce::Colours::white : accent);
        g.drawFittedText (packName + juce::String::fromUTF8 ("  \xe2\x96\xbe"), packArea.reduced (10, 0), juce::Justification::centredLeft, 1);
    }

    // Recessed OLED Patch Display
    {
        auto nr = nameArea.toFloat();
        drawOledFrame (g, nr, accent);
        if (hoverName)
        {
            g.setColour (accent.withAlpha (0.75f));
            g.drawRoundedRectangle (nr.reduced (0.5f), 5.0f, 1.1f);
        }
        const int idx = proc.currentPatchIndex();
        const juce::String cat = (pk && idx >= 0 && idx < (int) pk->patches.size()) ? pk->patches[(size_t) idx].category.toUpperCase() : juce::String();
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.setColour (accent.withAlpha (0.78f));
        g.drawText (cat, nameArea.withHeight (16).translated (0, 4), juce::Justification::centred);
        g.setFont (juce::FontOptions (17.5f, juce::Font::bold));
        g.setColour (hoverName ? juce::Colours::white : juce::Colour (0xfff2f4f8));
        auto name = proc.currentPatchName();
        if (name.isEmpty()) name = "Add packs to Music/soju/Packs";
        g.drawFittedText (name, nameArea.withTrimmedTop (15).reduced (14, 0), juce::Justification::centred, 1);
        if (proc.isLoading())
        {
            g.setColour (accent);
            g.fillEllipse (nr.getRight() - 12.0f, nr.getY() + 9.0f, 5.5f, 5.5f);
        }
    }

    // Stepper arrows
    auto arrow = [&] (juce::Rectangle<int> a, bool left)
    {
        juce::Path p;
        auto c = a.toFloat().getCentre();
        if (left) p.addTriangle (c.x + 3.5f, c.y - 5.5f, c.x + 3.5f, c.y + 5.5f, c.x - 4.5f, c.y);
        else      p.addTriangle (c.x - 3.5f, c.y - 5.5f, c.x - 3.5f, c.y + 5.5f, c.x + 4.5f, c.y);
        g.setColour (juce::Colour (0xcc151820));
        g.fillRoundedRectangle (a.toFloat(), 5.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (a.toFloat().reduced (0.5f), 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.82f));
        g.fillPath (p);
    };
    arrow (prevArea, true);
    arrow (nextArea, false);

    if (pk)
    {
        const int idx = proc.currentPatchIndex();
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (juce::Colours::white.withAlpha (0.48f));
        g.drawText (juce::String (idx + 1) + " / " + juce::String ((int) pk->patches.size()), 670, 16, 52, 32, juce::Justification::centred);
    }

    paintMeter (g);

    // Module cards for SHAPE & COLOUR
    drawModuleCard (g, { 20.0f, 72.0f, 380.0f, 160.0f }, accent, true);
    drawModuleCard (g, { 412.0f, 72.0f, 380.0f, 160.0f }, accent, true);

    auto drawSectionHdr = [&] (const char* t, float x, float w)
    {
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.setColour (accent.withAlpha (0.9f));
        g.drawText (t, (int) x, 80, (int) w, 14, juce::Justification::centred);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        const float mid = x + w * 0.5f;
        g.fillRect (x + 18.0f, 87.0f, mid - 46.0f - (x + 18.0f), 1.0f);
        g.fillRect (mid + 46.0f, 87.0f, (x + w - 18.0f) - (mid + 46.0f), 1.0f);
    };
    drawSectionHdr ("S H A P E", 20.0f, 380.0f);
    drawSectionHdr ("C O L O U R", 412.0f, 380.0f);

    // Always show BOTH crisp label and subtle live value under each main knob
    for (int i = 0; i < 6; ++i)
    {
        const int cx = kMainKX[i];
        const bool hot = (i == dragKnob || i == hoverKnob);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (hot ? juce::Colours::white : juce::Colour (0xd8cdd4e2));
        juce::String cap;
        for (auto ch : juce::String (kNames[i])) { cap << juce::String::charToString (ch) << " "; }
        g.drawText (cap.trimEnd(), cx - 18, kMainKY + kMainKN + 8, kMainKN + 36, 14, juce::Justification::centred);

        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (hot ? accent : accent.withAlpha (0.58f));
        g.drawText (valueText (i), cx - 18, kMainKY + kMainKN + 23, kMainKN + 36, 14, juce::Justification::centred);
    }

    // Footer bar
    g.setColour (juce::Colour (0xaa0a0c10));
    g.fillRect (0, H - 30, W, 30);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRect (0, H - 30, W, 1);
    g.setFont (juce::FontOptions (9.0f));
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.drawFittedText (pk ? pk->credit : juce::String ("soju looks for packs in Music/soju/Packs"), 20, H - 28, 540, 26, juce::Justification::centredLeft, 1);

    // FREAK drawer toggle pill with status LED
    {
        const bool active = expanded || proc.isFreakActive();
        auto fa = freakArea.toFloat();
        g.setColour (active ? accent.withAlpha (hoverFreak ? 0.30f : 0.20f) : juce::Colour (0xff151820));
        g.fillRoundedRectangle (fa, 5.0f);
        g.setColour (active ? accent.withAlpha (0.9f) : juce::Colours::white.withAlpha (hoverFreak ? 0.35f : 0.14f));
        g.drawRoundedRectangle (fa.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (active ? accent : juce::Colours::white.withAlpha (0.28f));
        g.fillEllipse (fa.getX() + 7.5f, fa.getCentreY() - 3.0f, 6.0f, 6.0f);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (active ? juce::Colours::white : juce::Colours::white.withAlpha (0.78f));
        g.drawText (expanded ? juce::String::fromUTF8 ("FREAK \xe2\x96\xb4") : juce::String::fromUTF8 ("FREAK \xe2\x96\xbe"),
                    freakArea.withTrimmedLeft (14), juce::Justification::centred);
    }

    // Tempo sync pill
    {
        const bool on = proc.syncOn();
        const bool loops = proc.patchHasLoops();
        auto a = syncArea.toFloat();
        g.setColour (hoverSync ? juce::Colour (0xff1c202a) : juce::Colour (0xff151820));
        g.fillRoundedRectangle (a, 5.0f);
        g.setColour (on ? accent.withAlpha (loops ? 0.65f : 0.30f) : juce::Colours::white.withAlpha (0.14f));
        g.drawRoundedRectangle (a.reduced (0.5f), 5.0f, 1.0f);
        g.setColour ((on ? accent : juce::Colours::white).withAlpha (on ? (loops ? 1.0f : 0.65f) : 0.32f));
        g.fillEllipse (a.getX() + 8.0f, a.getCentreY() - 3.0f, 6.0f, 6.0f);
        g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
        juce::String t = on ? "SYNC  " : "FREE  ";
        t << (proc.tempoFromHost() ? juce::String (proc.tempo(), 1) + " BPM" : juce::String ("no host BPM"));
        g.setColour (juce::Colours::white.withAlpha (on ? 0.85f : 0.45f));
        g.drawText (t, syncArea.withTrimmedLeft (20), juce::Justification::centredLeft);
    }

    if (expanded)
        paintDrawer (g);
}

void Panel::paintDrawer (juce::Graphics& g)
{
    const auto accent = look.accent;

    // Anodized dark drawer panel with dot grid
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff11141b), 0.0f, (float) kDrawerY,
                                             juce::Colour (0xff090a0e), 0.0f, (float) H_EXP, false));
    g.fillRect (0, kDrawerY, W, H_EXP - kDrawerY);
    g.setColour (juce::Colours::white.withAlpha (0.022f));
    for (int y = kDrawerY + 10; y < H_EXP; y += 10)
        for (int x = 10; x < W; x += 10)
            g.fillRect ((float) x, (float) y, 1.0f, 1.0f);

    // Glowing pack-accent separator
    g.setColour (accent.withAlpha (0.16f));
    g.fillRect (0, kDrawerY, W, 3);
    g.setColour (accent.withAlpha (0.62f));
    g.fillRect (0, kDrawerY, W, 1);

    // Top tab bar
    for (int i = 0; i < 4; ++i)
    {
        auto tr = tabRect (i);
        const bool isAct = (activeTab == i);
        drawPill (g, tr, kTabNames[i], isAct, accent, 9.8f);
        if (isAct)
        {
            g.setColour (accent);
            g.fillRoundedRectangle ((float) tr.getX() + 18.0f, (float) tr.getBottom() - 2.5f, (float) tr.getWidth() - 36.0f, 2.0f, 1.0f);
        }
    }

    // OLED status readout bar
    auto oled = juce::Rectangle<float> (496.0f, (float) kTabY, 296.0f, (float) kTabH);
    drawOledFrame (g, oled, accent);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (accent);

    juce::String oledText;
    if (activeTab == 0)
        oledText = "MODE: " + juce::String (kEngineNames[juce::jlimit (0, 4, getParamChoice ("mf_engine"))]).toUpperCase()
                 + "   |   " + juce::String (getParamChoice ("mf_vmode") == 0 ? "POLY" : getParamChoice ("mf_vmode") == 1 ? "PARA" : getParamChoice ("mf_vmode") == 2 ? "MONO" : "UNISON");
    else if (activeTab == 1)
    {
        static const char* ft[3] = { "LP 12dB", "BP 12dB", "HP 12dB" };
        oledText = juce::String (ft[juce::jlimit (0, 2, getParamChoice ("mf_ftype"))]) + "  |  CUT "
                 + valueText (0) + "  |  RES " + juce::String (juce::roundToInt (kRes.getValue())) + "%";
    }
    else if (activeTab == 2)
        oledText = matrixGrid.readoutText();
    else
        oledText = getBoolParam ("mf_arp")
            ? ("ARP ON  |  SEED #" + juce::String (getParamInt ("mf_adice")) + "  |  SPICE " + juce::String (juce::roundToInt (kArpSpice.getValue())) + "%")
            : "ARP BYPASSED  |  ENABLE TO SEQUENCE";
    g.drawText (oledText, oled.toNearestInt().reduced (10, 0), juce::Justification::centredLeft);

    switch (activeTab)
    {
        case 0: paintEngineTab (g); break;
        case 1: paintFilterModTab (g); break;
        case 2: paintMatrixTab (g); break;
        case 3: paintArpTab (g); break;
        default: break;
    }
}

void Panel::paintWaveformOled (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto accent = look.accent;
    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    const float p1 = (float) kP1.getValue() / 100.0f;
    const float p2 = (float) kP2.getValue() / 100.0f;
    const float p3 = (float) kP3.getValue() / 100.0f;

    drawOledFrame (g, r, accent);
    const float x0 = r.getX() + 8.0f, w = r.getWidth() - 16.0f;
    const float cy = r.getCentreY(), hh = r.getHeight() * 0.40f;

    // Highlight active playback window (loop in Classic, start/len in Sample, scan/cloud/hit window in Granular)
    if (eng == 0 && waveLoopS >= 0.0f && waveLoopE > waveLoopS)
    {
        const float lx = x0 + waveLoopS * w;
        const float lw = juce::jmax (3.0f, (waveLoopE - waveLoopS) * w);
        g.setColour (accent.withAlpha (0.14f));
        g.fillRect (lx, r.getY() + 2.0f, lw, r.getHeight() - 4.0f);
        g.setColour (accent.withAlpha (0.65f));
        g.fillRect (lx, r.getY() + 2.0f, 1.2f, r.getHeight() - 4.0f);
        g.fillRect (lx + lw, r.getY() + 2.0f, 1.2f, r.getHeight() - 4.0f);
    }
    else if (eng == 1)
    {
        const float sx = x0 + p1 * w;
        const float sw = juce::jmax (4.0f, juce::jlimit (0.01f, 1.0f, p2) * (1.0f - p1) * w);
        g.setColour (accent.withAlpha (0.16f));
        g.fillRect (sx, r.getY() + 2.0f, sw, r.getHeight() - 4.0f);
        g.setColour (accent);
        g.fillRect (sx, r.getY() + 2.0f, 1.5f, r.getHeight() - 4.0f);
        g.fillRect (sx + sw, r.getY() + 2.0f, 1.5f, r.getHeight() - 4.0f);
    }
    else if (eng >= 2)
    {
        const float cx = x0 + p1 * w;
        const float span = eng == 2 ? (0.04f + p2 * 0.22f) * w : (eng == 3 ? (0.06f + p3 * 0.35f) * w : (0.04f + p3 * 0.14f) * w);
        g.setColour (accent.withAlpha (0.13f));
        g.fillRect (juce::jmax (x0, cx - span * 0.5f), r.getY() + 2.0f, juce::jmin (w, span), r.getHeight() - 4.0f);
        // Animated grain particles
        const int dots = eng == 3 ? 8 : 5;
        for (int i = 0; i < dots; ++i)
        {
            const float ph = animPhase * (eng == 4 ? 2.8f : 1.1f) + (float) i * 1.73f;
            const float gx = juce::jlimit (x0 + 2.0f, x0 + w - 2.0f, cx + std::sin (ph) * span * 0.48f);
            const float gy = cy + std::cos (ph * 1.37f) * hh * (eng == 3 ? 0.78f : 0.45f);
            g.setColour (accent.withAlpha (0.35f + 0.45f * (0.5f + 0.5f * std::sin (ph * 2.0f))));
            g.fillEllipse (gx - 2.5f, gy - 2.5f, 5.0f, 5.0f);
        }
    }

    // Center axis
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (x0, cy, w, 1.0f);

    // Mirrored waveform bars
    const float bw = w / (float) Patch::kWaveBins;
    for (int i = 0; i < Patch::kWaveBins; ++i)
    {
        const float amp = hasWave ? waveBins[(size_t) i] : (0.18f + 0.16f * std::sin ((float) i * 0.25f));
        const float bh = juce::jmax (2.0f, amp * hh);
        const float bx = x0 + (float) i * bw;
        g.setColour ((hasWave ? accent : juce::Colours::white).withAlpha (hasWave ? 0.62f : 0.16f));
        g.fillRoundedRectangle (bx, cy - bh, juce::jmax (1.2f, bw - 1.2f), bh * 2.0f, 0.8f);
    }

    // Live playhead cursor
    const float pp = proc.getPlayPos();
    if (pp >= 0.0f)
    {
        const float px = x0 + juce::jlimit (0.0f, 1.0f, pp) * w;
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.fillRect (px - 0.8f, r.getY() + 3.0f, 1.6f, r.getHeight() - 6.0f);
    }

    // Micro badge inside OLED
    g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    const juce::String badge = eng == 0 ? (waveLoopS >= 0.0f ? "LOOPED SAMPLE" : "ONE-SHOT")
                             : (eng == 1 ? (p3 > 0.5f ? "SLICE LOOP" : "SLICE SHOT") : "GRANULAR FIELD");
    g.drawText (badge, r.toNearestInt().reduced (8, 5), juce::Justification::topRight);
}

void Panel::paintEngineTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    static const char* engShort[5] = { "CLASSIC", "SAMPLE", "SCAN", "CLOUD", "HIT" };
    static const char* vmodes[4]   = { "POLY", "PARA", "MONO", "UNISON" };

    drawModuleCard (g, { 20.0f, 320.0f, 384.0f, 224.0f }, accent, true);
    drawModuleCard (g, { 416.0f, 320.0f, 376.0f, 224.0f }, accent, true);

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText ("SAMPLER / GRANULAR ENGINE", 34, 329, 260, 14, juce::Justification::centredLeft);
    for (int i = 0; i < 5; ++i)
        drawPill (g, engineBtnRect (i), engShort[i], eng == i, accent, 9.2f);

    paintWaveformOled (g, waveOledRect());

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.85f));
    g.drawText ("VOICE MODE", 34, 486, 160, 14, juce::Justification::centredLeft);
    const int vm = juce::jlimit (0, 3, getParamChoice ("mf_vmode"));
    for (int i = 0; i < 4; ++i)
        drawPill (g, vmodeBtnRect (i), vmodes[i], vm == i, accent, 9.2f);

    // Right card: macro knobs
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText (eng == 0 ? "MACRO PARAMETERS  (SELECT ENGINE)" : "ENGINE MACROS", 434, 329, 320, 14, juce::Justification::centredLeft);

    static const char* pLabels[5][3] = {
        { "---", "---", "---" },
        { "START", "LENGTH", "LOOP / FADE" },
        { "SCAN POS", "GRAIN SIZE", "CHAOS" },
        { "POSITION", "DENSITY", "SPREAD" },
        { "START", "BURST RATE", "DECAY" }
    };
    const juce::Slider* pKnobs[3] = { &kP1, &kP2, &kP3 };
    for (int i = 0; i < 3; ++i)
    {
        const auto b = pKnobs[i]->getBounds();
        g.setColour (eng == 0 ? juce::Colours::white.withAlpha (0.28f) : juce::Colour (0xe6d4dbe8));
        g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
        g.drawText (pLabels[eng][i], b.getX() - 20, b.getBottom() + 2, b.getWidth() + 40, 13, juce::Justification::centred);
        g.setColour (eng == 0 ? juce::Colours::white.withAlpha (0.18f) : accent);
        g.drawText (juce::String (juce::roundToInt (pKnobs[i]->getValue())) + "%", b.getX() - 20, b.getBottom() + 15, b.getWidth() + 40, 12, juce::Justification::centred);
    }

    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (434, 458, 340, 1);

    // Glide label/value beside knob
    g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
    g.setColour (juce::Colour (0xe0cfd6e4));
    g.drawText ("GLIDE", 508, 484, 70, 15, juce::Justification::centredLeft);
    const float gs = glideTimeSec ((float) kGlide.getValue() / 100.0f);
    g.setColour (gs <= 0.001f ? juce::Colours::white.withAlpha (0.4f) : accent);
    g.drawText (gs <= 0.001f ? juce::String ("OFF") : juce::String (juce::roundToInt (gs * 1000.0f)) + " ms", 508, 500, 76, 15, juce::Justification::centredLeft);

    // Octave stepper + 5-dot LED indicator
    g.setColour (accent.withAlpha (0.85f));
    g.drawText ("OCTAVE", 624, 469, 130, 14, juce::Justification::centred);
    drawPill (g, octMinusRect(), "-", false, accent, 12.0f);
    drawPill (g, octPlusRect(), "+", false, accent, 12.0f);
    const int oct = getParamInt ("mf_oct");
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ((oct > 0 ? "+" : "") + juce::String (oct), 656, 492, 66, 28, juce::Justification::centred);
    for (int i = -2; i <= 2; ++i)
    {
        const bool lit = (i == oct);
        g.setColour (lit ? accent : juce::Colours::white.withAlpha (0.16f));
        g.fillEllipse (689.0f + (float) i * 11.0f - 2.5f, 526.0f, 5.0f, 5.0f);
    }
}

void Panel::paintFilterCurveOled (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawOledFrame (g, r, look.accent);
    const int ft = getParamChoice ("mf_ftype");
    const float cut01 = juce::jlimit (0.0f, 1.0f, (float) knobs[0].getValue() / 100.0f);
    const float res01 = juce::jlimit (0.0f, 1.0f, (float) kRes.getValue() / 100.0f);
    const float cx = 0.08f + cut01 * 0.84f;
    const float x0 = r.getX() + 6.0f, w = r.getWidth() - 12.0f;
    const float yBot = r.getBottom() - 7.0f, h = r.getHeight() - 16.0f;

    juce::Path curve;
    juce::Path fill;
    constexpr int N = 48;
    for (int i = 0; i <= N; ++i)
    {
        const float u = (float) i / (float) N;
        const float d = u - cx;
        float mag = 0.55f;
        const float peak = res01 * 0.65f * std::exp (-d * d / 0.0055f);
        if (ft == 0)      mag = (1.0f / (1.0f + std::exp (d * 20.0f))) * 0.60f + peak;
        else if (ft == 1) mag = std::exp (-d * d / (0.025f - res01 * 0.015f)) * (0.55f + res01 * 0.40f);
        else              mag = (1.0f / (1.0f + std::exp (-d * 20.0f))) * 0.60f + peak;
        mag = juce::jlimit (0.0f, 1.0f, mag);
        const float px = x0 + u * w;
        const float py = yBot - mag * h;
        if (i == 0) { curve.startNewSubPath (px, py); fill.startNewSubPath (px, yBot); }
        else        { curve.lineTo (px, py); }
        fill.lineTo (px, py);
    }
    fill.lineTo (x0 + w, yBot);
    fill.closeSubPath();

    g.setColour (look.accent.withAlpha (0.16f));
    g.fillPath (fill);
    g.setColour (look.accent);
    g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void Panel::paintCycEnvOled (juce::Graphics& g, juce::Rectangle<float> r)
{
    drawOledFrame (g, r, look.accent);
    const float rise = (float) kCRise.getValue() / 100.0f;
    const float fall = (float) kCFall.getValue() / 100.0f;
    const float shape = (float) kCShape.getValue() / 100.0f;
    const float amt = (float) kCAmt.getValue() / 100.0f;
    const float tot = juce::jmax (0.05f, rise + fall);
    const float split = juce::jlimit (0.12f, 0.88f, rise / tot);

    const float x0 = r.getX() + 10.0f, w = r.getWidth() - 20.0f;
    const float yBot = r.getBottom() - 8.0f, h = (r.getHeight() - 16.0f) * amt;
    const float expVal = shape < 0.5f ? (1.0f + (0.5f - shape) * 4.0f) : (1.0f / (1.0f + (shape - 0.5f) * 4.0f));
    const float expFall = (1.0f - shape) < 0.5f ? (1.0f + (0.5f - (1.0f - shape)) * 4.0f) : (1.0f / (1.0f + ((1.0f - shape) - 0.5f) * 4.0f));

    juce::Path curve, fill;
    constexpr int N = 56;
    for (int i = 0; i <= N; ++i)
    {
        const float u = (float) i / (float) N;
        float val = 0.0f;
        if (u <= split) val = std::pow (u / split, expVal);
        else            val = 1.0f - std::pow ((u - split) / (1.0f - split), expFall);
        const float px = x0 + u * w;
        const float py = yBot - val * h;
        if (i == 0) { curve.startNewSubPath (px, py); fill.startNewSubPath (px, yBot); }
        else        { curve.lineTo (px, py); }
        fill.lineTo (px, py);
    }
    fill.lineTo (x0 + w, yBot);
    fill.closeSubPath();

    g.setColour (look.accent.withAlpha (0.15f));
    g.fillPath (fill);
    g.setColour (look.accent);
    g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Live modulator output bar on right edge
    const float live = juce::jlimit (0.0f, 1.0f, proc.getModSourceLevel (0));
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.fillRoundedRectangle (r.getRight() - 7.0f, r.getY() + 6.0f, 3.0f, r.getHeight() - 12.0f, 1.5f);
    if (live > 0.01f)
    {
        const float bh = (r.getHeight() - 12.0f) * live;
        g.setColour (look.accent);
        g.fillRoundedRectangle (r.getRight() - 7.0f, r.getBottom() - 6.0f - bh, 3.0f, bh, 1.5f);
    }
}

void Panel::paintFilterModTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawModuleCard (g, { 20.0f, 320.0f, 204.0f, 224.0f }, accent, true);
    drawModuleCard (g, { 236.0f, 320.0f, 308.0f, 224.0f }, accent, true);
    drawModuleCard (g, { 556.0f, 320.0f, 236.0f, 224.0f }, accent, true);

    auto drawLbl = [&] (const juce::Slider& s, const char* lbl, const juce::String& val)
    {
        const auto b = s.getBounds();
        g.setColour (juce::Colour (0xe0cfd6e4));
        g.setFont (juce::FontOptions (8.8f, juce::Font::bold));
        g.drawText (lbl, b.getX() - 10, b.getBottom() + 1, b.getWidth() + 20, 13, juce::Justification::centred);
        g.setColour (accent.withAlpha (0.9f));
        g.drawText (val, b.getX() - 10, b.getBottom() + 13, b.getWidth() + 20, 12, juce::Justification::centred);
    };

    // Card 1: SVF Filter
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText ("12dB SVF FILTER", 34, 329, 176, 14, juce::Justification::centredLeft);
    const int ft = getParamChoice ("mf_ftype");
    static const char* ftN[3] = { "LP", "BP", "HP" };
    for (int i = 0; i < 3; ++i) drawPill (g, ftypeBtnRect (i), ftN[i], ft == i, accent, 9.5f);
    paintFilterCurveOled (g, filterOledRect());
    drawLbl (kRes, "RESONANCE", juce::String (juce::roundToInt (kRes.getValue())) + "%");
    drawLbl (kFEnv, "ENV AMT", (kFEnv.getValue() >= 0.0 ? "+" : "") + juce::String (juce::roundToInt (kFEnv.getValue())) + "%");

    // Card 2: Cycling Env
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText ("CYCLING ENVELOPE", 250, 329, 260, 14, juce::Justification::centredLeft);
    const int cm = getParamChoice ("mf_cmode");
    static const char* cmN[3] = { "ENV", "RUN", "LOOP" };
    for (int i = 0; i < 3; ++i) drawPill (g, cmodeBtnRect (i), cmN[i], cm == i, accent, 9.5f);
    paintCycEnvOled (g, cycOledRect());
    drawLbl (kCRise, "RISE", juce::String (juce::roundToInt (cycTimeSec ((float) kCRise.getValue() / 100.0f) * 1000.0f)) + " ms");
    drawLbl (kCFall, "FALL", juce::String (juce::roundToInt (cycTimeSec ((float) kCFall.getValue() / 100.0f) * 1000.0f)) + " ms");
    drawLbl (kCShape, "SHAPE", juce::String (juce::roundToInt (kCShape.getValue())) + "%");
    drawLbl (kCAmt, "AMT", juce::String (juce::roundToInt (kCAmt.getValue())) + "%");

    // Card 3: LFO with custom vector mini-waveform buttons
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText ("LFO MODULATOR", 570, 329, 180, 14, juce::Justification::centredLeft);
    const int ls = getParamChoice ("mf_lshape");
    static const char* lsN[6] = { "SIN", "TRI", "SAW", "SQR", "S&H", "RND" };
    for (int i = 0; i < 6; ++i)
    {
        auto br = lshapeBtnRect (i);
        const bool isAct = (ls == i);
        drawPill (g, br, {}, isAct, accent, 8.5f);
        drawLfoIcon (g, br.toFloat().reduced (14.0f, 6.0f).translated (0.0f, -2.5f), i,
                     isAct ? juce::Colours::white : accent.withAlpha (0.75f));
        g.setFont (juce::FontOptions (7.2f, juce::Font::bold));
        g.setColour (isAct ? accent : juce::Colours::white.withAlpha (0.5f));
        g.drawText (lsN[i], br.withTrimmedTop (15), juce::Justification::centred);
    }

    const bool lsync = getBoolParam ("mf_lsync");
    drawPill (g, lsyncBtnRect(), lsync ? "SYNC ON" : "FREE HZ", lsync, accent, 9.2f);
    const float lr = (float) kLRate.getValue() / 100.0f;
    const juce::String lrText = lsync ? juce::String (kLfoSyncLabels[lfoSyncIndex (lr)]) : (juce::String (lfoRateHz (lr), 2) + " Hz");
    drawLbl (kLRate, "RATE", lrText);

    // Live bipolar LFO bar
    const float lv = juce::jlimit (-1.0f, 1.0f, proc.getModSourceLevel (2));
    auto bar = juce::Rectangle<float> (686.0f, 480.0f, 86.0f, 8.0f);
    g.setColour (kOledBg);
    g.fillRoundedRectangle (bar, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (bar, 4.0f, 0.8f);
    const float midX = bar.getCentreX();
    const float bw = std::abs (lv) * (bar.getWidth() * 0.46f);
    g.setColour (lv >= 0.0f ? accent : kCyan);
    g.fillRoundedRectangle (lv >= 0.0f ? midX : midX - bw, bar.getY() + 1.5f, juce::jmax (2.0f, bw), bar.getHeight() - 3.0f, 2.0f);
    g.setFont (juce::FontOptions (8.0f, juce::Font::bold));
    g.setColour (juce::Colours::white.withAlpha (0.48f));
    g.drawText ("LIVE OUT", 686, 492, 86, 12, juce::Justification::centred);
}

void Panel::paintMatrixTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawModuleCard (g, { 20.0f, 320.0f, 772.0f, 224.0f }, accent, true);
    g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText ("5x7 MODULATION MATRIX", 34, 329, 200, 16, juce::Justification::centredLeft);

    // Polarity legend
    g.setColour (accent);
    g.fillEllipse (240.0f, 334.0f, 6.0f, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.58f));
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("POSITIVE", 250, 329, 64, 16, juce::Justification::centredLeft);

    g.setColour (kCyan);
    g.fillEllipse (320.0f, 334.0f, 6.0f, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.58f));
    g.drawText ("NEGATIVE", 330, 329, 64, 16, juce::Justification::centredLeft);

    drawPill (g, matrixClearRect(), "CLEAR ALL", false, accent, 9.0f);
}

void Panel::paintArpTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    drawModuleCard (g, { 20.0f, 320.0f, 428.0f, 224.0f }, accent, true);
    drawModuleCard (g, { 460.0f, 320.0f, 332.0f, 224.0f }, accent, true);

    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.9f));
    g.drawText ("ARPEGGIATOR", 34, 329, 200, 14, juce::Justification::centredLeft);
    g.drawText ("SPICE & DICE", 476, 329, 200, 14, juce::Justification::centredLeft);

    const bool arpOn = getBoolParam ("mf_arp");
    const bool holdOn = getBoolParam ("mf_ahold");
    drawPill (g, arpOnRect(), arpOn ? "ARP: ON" : "ARP: OFF", arpOn, accent, 10.2f);
    drawPill (g, arpHoldRect(), "HOLD", holdOn, accent, 9.8f);

    // Octaves stepper
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
    g.drawText ("OCTAVES", 324, 340, 104, 13, juce::Justification::centred);
    drawPill (g, arpOctMinusRect(), "-", false, accent, 12.0f);
    drawPill (g, arpOctPlusRect(), "+", false, accent, 12.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (juce::String (getParamInt ("mf_aoct")), 356, 356, 40, 30, juce::Justification::centred);

    // Mode pills
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (8.8f, juce::Font::bold));
    g.drawText ("PATTERN MODE", 34, 404, 200, 14, juce::Justification::centredLeft);
    const int am = getParamChoice ("mf_amode");
    static const char* amN[4] = { "UP", "ORDER", "RANDOM", "PATTERN" };
    for (int i = 0; i < 4; ++i) drawPill (g, arpModeRect (i), amN[i], am == i, accent, 9.5f);

    // Rate pills
    g.setColour (accent.withAlpha (0.85f));
    g.drawText ("TEMPO DIVISION", 34, 470, 200, 14, juce::Justification::centredLeft);
    const int ar = getParamChoice ("mf_arate");
    for (int i = 0; i < 6; ++i) drawPill (g, arpRateRect (i), kArpRateNames[i], ar == i, accent, 9.2f);

    // Gate & Spice labels
    auto drawLbl = [&] (const juce::Slider& s, const char* lbl, const juce::String& val)
    {
        const auto b = s.getBounds();
        g.setColour (juce::Colour (0xe0cfd6e4));
        g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
        g.drawText (lbl, b.getX() - 10, b.getBottom() + 2, b.getWidth() + 20, 13, juce::Justification::centred);
        g.setColour (accent);
        g.drawText (val, b.getX() - 10, b.getBottom() + 14, b.getWidth() + 20, 12, juce::Justification::centred);
    };
    drawLbl (kArpGate, "GATE", juce::String (juce::roundToInt (kArpGate.getValue())) + "%");
    drawLbl (kArpSpice, "SPICE", juce::String (juce::roundToInt (kArpSpice.getValue())) + "%");

    // Tactile DICE pad with vector die icon
    auto dr = diceBtnRect().toFloat();
    g.setColour (accent.withAlpha (0.14f));
    g.fillRoundedRectangle (dr, 7.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.drawRoundedRectangle (dr.reduced (0.5f), 7.0f, 1.2f);
    drawDiceIcon (g, dr.withHeight (44.0f).translated (0.0f, 6.0f), accent);
    g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
    g.setColour (juce::Colours::white);
    g.drawText ("DICE #" + juce::String (getParamInt ("mf_adice")), diceBtnRect().withTrimmedTop (48), juce::Justification::centred);

    // 16-step live spiced LED sequencer strip
    const uint32_t seed = (uint32_t) juce::jlimit (0, 9999, getParamInt ("mf_adice"));
    const float spice = (float) kArpSpice.getValue() / 100.0f;
    const int step = proc.getArpStep() & 15;
    auto stripBg = juce::Rectangle<float> (476.0f, 474.0f, 300.0f, 46.0f);
    drawOledFrame (g, stripBg, accent);
    const float sw = (stripBg.getWidth() - 16.0f) / 16.0f;
    for (int i = 0; i < 16; ++i)
    {
        const float hRest = (float) (hashStep (seed, (uint32_t) i, 1u) & 0xffffu) / 65535.0f;
        const float hVel  = (float) (hashStep (seed, (uint32_t) i, 3u) & 0xffffu) / 65535.0f;
        const bool muted = spice > 0.01f && hRest < spice * 0.30f;
        const float barH = muted ? 3.0f : (8.0f + (0.45f + (hVel - 0.5f) * spice * 0.8f) * 26.0f);
        const bool lit = arpOn && (i == step);
        g.setColour (lit ? juce::Colours::white : (muted ? juce::Colours::white.withAlpha (0.10f) : accent.withAlpha (0.58f)));
        g.fillRoundedRectangle (stripBg.getX() + 8.0f + (float) i * sw, stripBg.getBottom() - 6.0f - barH, sw - 2.6f, barH, 1.5f);
    }
}

void Panel::mouseMove (const juce::MouseEvent& e)
{
    auto p = e.getEventRelativeTo (this).getPosition();
    int hk = -1;
    for (int i = 0; i < 6; ++i) if (knobs[(size_t) i].getBounds().contains (p)) hk = i;
    const bool hn = nameArea.contains (p), hp = packArea.contains (p), hs = syncArea.contains (p), hf = freakArea.contains (p);
    if (hk != hoverKnob || hn != hoverName || hp != hoverPack || hs != hoverSync || hf != hoverFreak)
    {
        hoverKnob = hk; hoverName = hn; hoverPack = hp; hoverSync = hs; hoverFreak = hf;
        repaint();
    }
}

void Panel::mouseExit (const juce::MouseEvent&)
{
    if (dragKnob >= 0) return;
    if (hoverKnob != -1 || hoverName || hoverPack || hoverSync || hoverFreak)
    {
        hoverKnob = -1; hoverName = false; hoverPack = false; hoverSync = false; hoverFreak = false;
        repaint();
    }
}

void Panel::mouseDown (const juce::MouseEvent&) {}

void Panel::mouseUp (const juce::MouseEvent& e)
{
    if (e.eventComponent != this) return;
    auto p = e.getPosition();

    if (prevArea.contains (p)) { proc.stepPatch (-1); return; }
    if (nextArea.contains (p)) { proc.stepPatch (1); return; }
    if (nameArea.contains (p)) { showPatchMenu(); return; }
    if (packArea.contains (p)) { showPackMenu(); return; }
    if (syncArea.contains (p)) { proc.toggleSync(); repaint(); return; }
    if (freakArea.contains (p))
    {
        expanded = ! expanded;
        setSize (W, currentHeight());
        updateDrawerVisibility();
        if (onToggleExpand) onToggleExpand (expanded);
        return;
    }

    if (! expanded || p.y < kDrawerY) return;

    for (int i = 0; i < 4; ++i)
        if (tabRect (i).contains (p)) { activeTab = i; updateDrawerVisibility(); return; }

    if (activeTab == 0)
    {
        for (int i = 0; i < 5; ++i) if (engineBtnRect (i).contains (p)) { setParamChoice ("mf_engine", i); return; }
        for (int i = 0; i < 4; ++i) if (vmodeBtnRect (i).contains (p))  { setParamChoice ("mf_vmode", i); return; }
        if (octMinusRect().contains (p)) { setParamInt ("mf_oct", juce::jlimit (-2, 2, getParamInt ("mf_oct") - 1)); return; }
        if (octPlusRect().contains (p))  { setParamInt ("mf_oct", juce::jlimit (-2, 2, getParamInt ("mf_oct") + 1)); return; }
    }
    else if (activeTab == 1)
    {
        for (int i = 0; i < 3; ++i) if (ftypeBtnRect (i).contains (p))  { setParamChoice ("mf_ftype", i); return; }
        for (int i = 0; i < 3; ++i) if (cmodeBtnRect (i).contains (p))  { setParamChoice ("mf_cmode", i); return; }
        for (int i = 0; i < 6; ++i) if (lshapeBtnRect (i).contains (p)) { setParamChoice ("mf_lshape", i); return; }
        if (lsyncBtnRect().contains (p)) { toggleBoolParam ("mf_lsync"); return; }
    }
    else if (activeTab == 2)
    {
        if (matrixClearRect().contains (p)) { matrixGrid.clearAll(); return; }
    }
    else if (activeTab == 3)
    {
        if (arpOnRect().contains (p))   { toggleBoolParam ("mf_arp"); return; }
        if (arpHoldRect().contains (p)) { toggleBoolParam ("mf_ahold"); return; }
        for (int i = 0; i < 4; ++i) if (arpModeRect (i).contains (p)) { setParamChoice ("mf_amode", i); return; }
        for (int i = 0; i < 6; ++i) if (arpRateRect (i).contains (p)) { setParamChoice ("mf_arate", i); return; }
        if (arpOctMinusRect().contains (p)) { setParamInt ("mf_aoct", juce::jlimit (1, 4, getParamInt ("mf_aoct") - 1)); return; }
        if (arpOctPlusRect().contains (p))  { setParamInt ("mf_aoct", juce::jlimit (1, 4, getParamInt ("mf_aoct") + 1)); return; }
        if (diceBtnRect().contains (p))
        {
            const int seed = (int) (xorshift32 (diceRng) % 9999u);
            setParamInt ("mf_adice", seed);
            return;
        }
    }
}

void Panel::showPatchMenu()
{
    auto* pk = proc.currentPack();
    if (pk == nullptr) { showPackMenu(); return; }
    juce::PopupMenu menu;
    for (auto& cat : pk->categories())
    {
        juce::PopupMenu sub;
        for (auto& pi : pk->patches)
            if (pi.category == cat)
                sub.addItem (pi.index + 1, pi.name, true, pi.index == proc.currentPatchIndex());
        menu.addSubMenu (cat.isEmpty() ? juce::String ("Patches") : cat, sub);
    }
    juce::Component::SafePointer<Panel> safeThis (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (nameArea)),
                        [safeThis] (int r)
                        {
                            if (safeThis != nullptr && r > 0)
                                safeThis->proc.selectPatch (r - 1);
                        });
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
                            else if (r > 0) safeThis->proc.selectPack (r - 1, 0, true);
                        });
}

SojuEditor::SojuEditor (SojuProcessor& p) : AudioProcessorEditor (p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    proc.onPatchChanged = [this] { panel.refresh(); };
    panel.onToggleExpand = [this] (bool exp) { applyPanelSize (exp); };
    setResizable (true, true);
    applyPanelSize (false);
}

SojuEditor::~SojuEditor()
{
    panel.onToggleExpand = nullptr;
    proc.onPatchChanged = nullptr;
}

void SojuEditor::setDrawerStateForTests (bool expanded, int tab)
{
    panel.setDrawerStateForTests (expanded, tab);
    applyPanelSize (expanded);
}

void SojuEditor::applyPanelSize (bool expanded)
{
    const int ph = expanded ? Panel::H_EXP : Panel::H;
    setResizeLimits (Panel::W * 3 / 4, ph * 3 / 4, Panel::W * 2, ph * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) Panel::W / (double) ph);
    setSize (Panel::W, ph);
    resized();
}

void SojuEditor::resized()
{
    const float ph = (float) panel.currentHeight();
    const float s = juce::jmin ((float) getWidth() / (float) Panel::W, (float) getHeight() / ph);
    panel.setTransform (juce::AffineTransform::scale (s));
}
} // namespace soju
