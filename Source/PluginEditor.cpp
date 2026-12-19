#include "PluginEditor.h"

namespace soju
{
static const char* kIds[6]   = { "tone", "attack", "release", "motion", "echo", "space" };
static const char* kNames[6] = { "TONE", "ATTACK", "RELEASE", "MOTION", "ECHO", "SPACE" };
static constexpr int KN = 84, KY = 96, KX0 = 44, KDX = 128;

// Drawer geometry constants (y = 270..540)
static constexpr int kDrawerY = 270;
static constexpr int kTabY = 278, kTabH = 26;
static const char* kTabNames[4] = { "ENGINE", "FILTER & MOD", "MATRIX", "ARP" };

static inline juce::Rectangle<int> tabRect (int i) { return { 20 + i * 116, kTabY, 108, kTabH }; }

static inline juce::Rectangle<int> engineBtnRect (int i) { return { 24 + i * 74, 344, 68, 28 }; }
static inline juce::Rectangle<int> vmodeBtnRect (int i)  { return { 24 + i * 74, 428, 68, 26 }; }
static inline juce::Rectangle<int> octMinusRect()        { return { 674, 428, 28, 26 }; }
static inline juce::Rectangle<int> octPlusRect()         { return { 746, 428, 28, 26 }; }

static inline juce::Rectangle<int> ftypeBtnRect (int i)  { return { 24 + i * 48, 344, 44, 24 }; }
static inline juce::Rectangle<int> cmodeBtnRect (int i)  { return { 232 + i * 64, 344, 58, 24 }; }
static inline juce::Rectangle<int> lshapeBtnRect (int i) { return { 544 + (i % 3) * 80, 344 + (i / 3) * 28, 74, 24 }; }
static inline juce::Rectangle<int> lsyncBtnRect()        { return { 704, 434, 72, 26 }; }

static inline juce::Rectangle<int> matrixClearRect()     { return { 682, 314, 104, 24 }; }

static inline juce::Rectangle<int> arpOnRect()           { return { 24, 344, 92, 28 }; }
static inline juce::Rectangle<int> arpHoldRect()         { return { 124, 344, 80, 28 }; }
static inline juce::Rectangle<int> arpModeRect (int i)   { return { 24 + i * 78, 404, 72, 26 }; }
static inline juce::Rectangle<int> arpRateRect (int i)   { return { 24 + i * 52, 462, 47, 26 }; }
static inline juce::Rectangle<int> arpOctMinusRect()     { return { 366, 344, 28, 28 }; }
static inline juce::Rectangle<int> arpOctPlusRect()      { return { 436, 344, 28, 28 }; }
static inline juce::Rectangle<int> diceBtnRect()         { return { 684, 392, 96, 56 }; }

static void drawPill (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text,
                      bool active, juce::Colour accent, float fontSize = 10.0f)
{
    auto rf = r.toFloat();
    g.setColour (active ? accent.withAlpha (0.22f) : juce::Colours::white.withAlpha (0.05f));
    g.fillRoundedRectangle (rf, 5.0f);
    g.setColour (active ? accent.withAlpha (0.9f) : juce::Colours::white.withAlpha (0.14f));
    g.drawRoundedRectangle (rf.reduced (0.5f), 5.0f, 1.0f);
    g.setColour (active ? juce::Colours::white : juce::Colour (0xc0ccd3e0));
    g.setFont (juce::FontOptions (fontSize, juce::Font::bold));
    g.drawText (text, r, juce::Justification::centred);
}

void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const auto c = r.getCentre();
    const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 2.0f;
    const float ang = a0 + pos * (a1 - a0);
    juce::Path track; track.addCentredArc (c.x, c.y, R, R, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.09f));
    g.strokePath (track, juce::PathStrokeType (R > 26.0f ? 3.2f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.002f)
    {
        juce::Path val; val.addCentredArc (c.x, c.y, R, R, 0, a0, ang, true);
        g.setColour (accent.withAlpha (s.isMouseOverOrDragging() ? 0.28f : 0.16f));
        g.strokePath (val, juce::PathStrokeType (R > 26.0f ? 7.0f : 5.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (val, juce::PathStrokeType (R > 26.0f ? 3.2f : 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float rb = juce::jmax (8.0f, R - (R > 26.0f ? 9.0f : 6.5f));
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - rb - 1.5f, c.y - rb + 0.5f, (rb + 1.5f) * 2, (rb + 1.5f) * 2);
    juce::ColourGradient body (juce::Colour (0xff35373d), c.x, c.y - rb, juce::Colour (0xff1b1c20), c.x, c.y + rb, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (c.x - rb + 0.5f, c.y - rb + 0.5f, rb * 2 - 1, rb * 2 - 1, 1.0f);
    const auto dir = juce::Point<float> (std::sin (ang), -std::cos (ang));
    g.setColour (juce::Colour (0xfff2f3f5));
    g.drawLine (juce::Line<float> (c + dir * (rb * 0.35f), c + dir * (rb - 3.5f)), R > 26.0f ? 2.6f : 2.0f);
}

// ============================================================
// ModMatrixGrid (5 sources x 7 destinations)
// ============================================================
static constexpr int kMatLabelW = 68, kMatHdrH = 26;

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
    if (s < 0 || d < 0) return "DRAG CELL TO MODULATE  |  DBL-CLICK RESET";
    const float v = getDepth (s, d);
    return juce::String (kModSourceNames[s]) + " -> " + juce::String (kModDestNames[d]) + "   "
           + (v >= 0.0f ? "+" : "") + juce::String (v, 0) + "%";
}

void ModMatrixGrid::paint (juce::Graphics& g)
{
    const int cw = (getWidth() - kMatLabelW) / kModDests;
    const int ch = (getHeight() - kMatHdrH) / kModSources;
    const auto negCol = juce::Colour (0xff4cc9f0);

    // Column headers
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    for (int d = 0; d < kModDests; ++d)
    {
        g.setColour (selDst == d || dragDst == d ? accent : juce::Colours::white.withAlpha (0.55f));
        g.drawText (kModDestNames[d], kMatLabelW + d * cw, 0, cw, kMatHdrH, juce::Justification::centred);
    }

    // Row labels + live activity dot + cells
    for (int s = 0; s < kModSources; ++s)
    {
        const int y = kMatHdrH + s * ch;
        const float lvl = std::abs (proc.getModSourceLevel (s));
        g.setColour (accent.withAlpha (0.15f + juce::jlimit (0.0f, 0.85f, lvl)));
        g.fillEllipse (8.0f, (float) y + (float) ch * 0.5f - 3.0f, 6.0f, 6.0f);

        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (selSrc == s || dragSrc == s ? accent : juce::Colours::white.withAlpha (0.7f));
        g.drawText (kModSourceNames[s], 20, y, kMatLabelW - 24, ch, juce::Justification::centredLeft);

        for (int d = 0; d < kModDests; ++d)
        {
            const int x = kMatLabelW + d * cw;
            auto cell = juce::Rectangle<float> ((float) x + 3.0f, (float) y + 3.0f, (float) cw - 6.0f, (float) ch - 6.0f);
            const bool activeCell = (s == dragSrc && d == dragDst) || (s == selSrc && d == selDst);
            g.setColour (activeCell ? juce::Colours::white.withAlpha (0.10f) : juce::Colours::white.withAlpha (0.035f));
            g.fillRoundedRectangle (cell, 4.0f);
            g.setColour (activeCell ? accent.withAlpha (0.75f) : juce::Colours::white.withAlpha (0.08f));
            g.drawRoundedRectangle (cell, 4.0f, 1.0f);

            const float depth = getDepth (s, d);
            const float mag = std::abs (depth) / 100.0f;
            if (mag > 0.005f)
            {
                const auto col = depth >= 0.0f ? accent : negCol;
                const float r = 3.0f + mag * 4.5f;
                const auto c = cell.getCentre();
                g.setColour (col.withAlpha (0.28f + lvl * 0.35f));
                g.fillEllipse (c.x - r - 2.0f, c.y - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);
                g.setColour (col);
                g.fillEllipse (c.x - r * 0.65f, c.y - r * 0.65f, r * 1.3f, r * 1.3f);
                g.setFont (juce::FontOptions (8.5f, juce::Font::bold));
                g.setColour (juce::Colours::white.withAlpha (0.82f));
                g.drawText (juce::String (juce::roundToInt (depth)), cell.toNearestInt().withTrimmedTop (ch / 2 - 2), juce::Justification::centredBottom);
            }
            else
            {
                g.setColour (juce::Colours::white.withAlpha (0.16f));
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
    const float delta = (float) (dragStartY - e.y) * 1.4f;
    setDepth (dragSrc, dragDst, dragStartVal + delta);
}

void ModMatrixGrid::mouseUp (const juce::MouseEvent&)
{
    dragSrc = dragDst = -1;
    repaint();
}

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
    if (hitCell (e.getPosition(), s, d))
        setDepth (s, d, 0.0f);
}

void ModMatrixGrid::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    int s = -1, d = -1;
    if (hitCell (e.getPosition(), s, d))
        setDepth (s, d, getDepth (s, d) + wheel.deltaY * 18.0f);
}

// ============================================================
// Panel
// ============================================================
void Panel::setupDrawerKnob (juce::Slider& s, const char* paramId)
{
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setMouseDragSensitivity (200);
    s.setVelocityBasedMode (false);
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
        k.setLookAndFeel (&look);
        k.setPopupDisplayEnabled (false, false, nullptr);
        k.onDragStart = [this, i] { dragKnob = i; repaint(); };
        k.onDragEnd = [this] { dragKnob = -1; repaint(); };
        k.onValueChange = [this] { repaint (0, 180, W, 50); };
        addAndMakeVisible (k);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, kIds[i], k));
        k.addMouseListener (this, false);
    }

    // Drawer controls
    setupDrawerKnob (kP1, "mf_p1");
    setupDrawerKnob (kP2, "mf_p2");
    setupDrawerKnob (kP3, "mf_p3");
    setupDrawerKnob (kGlide, "mf_glide");

    setupDrawerKnob (kRes, "mf_res");
    setupDrawerKnob (kFEnv, "mf_fenv");
    setupDrawerKnob (kCRise, "mf_crise");
    setupDrawerKnob (kCFall, "mf_cfall");
    setupDrawerKnob (kCShape, "mf_cshape");
    setupDrawerKnob (kCAmt, "mf_camt");
    setupDrawerKnob (kLRate, "mf_lrate");

    setupDrawerKnob (kArpGate, "mf_agate");
    setupDrawerKnob (kArpSpice, "mf_aspice");

    addChildComponent (matrixGrid);

    setSize (W, H);
    updateDrawerVisibility();
    refresh();
    startTimerHz (15);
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
    for (auto& k : knobs) k.repaint();
    repaint();
}

void Panel::timerCallback()
{
    auto nm = proc.currentPatchName() + (proc.isLoading() ? "*" : "");
    if (nm != shownName) { shownName = nm; refresh(); }
    const float t = proc.tempoFromHost() ? proc.tempo() : 0.0f;
    if (std::abs (t - shownTempo) > 1e-3f || proc.syncOn() != shownSync || proc.patchHasLoops() != shownLoops)
    {
        shownTempo = t; shownSync = proc.syncOn(); shownLoops = proc.patchHasLoops();
        repaint (syncArea.expanded (4));
    }
    if (expanded && (activeTab == 2 || activeTab == 3))
    {
        if (activeTab == 2) matrixGrid.repaint();
        repaint (0, 304, W, 32); // OLED readout & arp LEDs
        if (activeTab == 3) repaint (460, 460, 320, 40);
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
        knobs[(size_t) i].setBounds (KX0 + i * KDX, KY, KN, KN);

    // Engine tab knobs
    kP1.setBounds (440, 344, 68, 68);
    kP2.setBounds (546, 344, 68, 68);
    kP3.setBounds (652, 344, 68, 68);
    kGlide.setBounds (520, 418, 56, 56);

    // Filter & Mod tab knobs
    kRes.setBounds (30, 398, 62, 62);
    kFEnv.setBounds (114, 398, 62, 62);

    kCRise.setBounds (236, 398, 62, 62);
    kCFall.setBounds (312, 398, 62, 62);
    kCShape.setBounds (388, 398, 62, 62);
    kCAmt.setBounds (464, 398, 62, 62);

    kLRate.setBounds (590, 410, 62, 62);

    // Matrix tab grid
    matrixGrid.setBounds (24, 346, 764, 178);

    // Arp tab knobs
    kArpGate.setBounds (492, 384, 68, 68);
    kArpSpice.setBounds (586, 384, 68, 68);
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
        case 0: { const float hz = toneHz (v); return v >= 99.9f ? juce::String ("open") : hz >= 1000 ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }
        case 1: return secs (attackSec (v));
        case 2: return secs (releaseSec (v));
        default: return juce::String (juce::roundToInt (v)) + "%";
    }
}

void Panel::paint (juce::Graphics& g)
{
    const auto* pk = proc.currentPack();
    const auto accent = look.accent;
    // Top background
    if (pk != nullptr && pk->background.isValid())
        g.drawImage (pk->background, juce::Rectangle<float> (0, 0, (float) W, (float) H), juce::RectanglePlacement::fillDestination);
    else
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff131519), 0, 0, juce::Colour (0xff0b0c0f), 0, (float) H, false));
        g.fillRect (0, 0, W, H);
        juce::ColourGradient glow (accent.withAlpha (0.10f), W * 0.5f, KY + KN * 0.55f, accent.withAlpha (0.0f), W * 0.5f + W * 0.55f, KY + KN * 0.55f, true);
        g.setGradientFill (glow); g.fillRect (0, 0, W, H);
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        for (int y = 68; y < H; y += 8)
            for (int x = 4; x < W; x += 8)
                g.fillRect ((float) x, (float) y, 0.8f, 0.8f);
    }

    // Header
    g.setColour (juce::Colours::white.withAlpha (0.03f)); g.fillRect (0, 0, W, 62);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.fillRect (0, 62, W, 1);
    g.setColour (accent); g.fillRect (0, 62, 80, 1);
    g.setColour (accent); g.fillEllipse (24, 25, 10, 10);
    g.setColour (juce::Colour (0xffeef0f3));
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("soju", 40, 14, 60, 32, juce::Justification::centredLeft);

    const juce::String packName = pk ? pk->name.toUpperCase() : juce::String ("NO PACKS");
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (hoverPack ? accent.brighter (0.3f) : accent);
    g.drawText (packName + juce::String::fromUTF8 ("  \xe2\x96\xbe"), packArea, juce::Justification::centredLeft);

    const int idx = proc.currentPatchIndex();
    const juce::String cat = (pk && idx >= 0 && idx < (int) pk->patches.size()) ? pk->patches[(size_t) idx].category.toUpperCase() : juce::String();
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawText (cat, nameArea.withHeight (16).translated (0, 4), juce::Justification::centred);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.setColour (hoverName ? juce::Colours::white : juce::Colour (0xfff2f3f5));
    auto name = proc.currentPatchName();
    if (name.isEmpty()) name = "Add packs to Music/soju/Packs";
    g.drawFittedText (name, nameArea.withTrimmedTop (16), juce::Justification::centred, 1);
    if (proc.isLoading())
    {
        g.setColour (accent.withAlpha (0.8f));
        g.fillEllipse ((float) nameArea.getRight() - 8, 30, 5, 5);
    }

    // Arrows
    auto arrow = [&] (juce::Rectangle<int> a, bool left)
    {
        juce::Path p;
        auto c = a.toFloat().getCentre();
        if (left) p.addTriangle (c.x + 4, c.y - 6, c.x + 4, c.y + 6, c.x - 5, c.y);
        else p.addTriangle (c.x - 4, c.y - 6, c.x - 4, c.y + 6, c.x + 5, c.y);
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (a.toFloat().reduced (3), 6);
        g.setColour (juce::Colours::white.withAlpha (0.75f)); g.fillPath (p);
    };
    arrow (prevArea, true); arrow (nextArea, false);
    if (pk)
    {
        g.setFont (juce::FontOptions (10.0f));
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawText (juce::String (idx + 1) + " / " + juce::String ((int) pk->patches.size()), 744, 14, 56, 34, juce::Justification::centred);
    }

    // Section labels
    g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
    auto section = [&] (const char* t, int x0, int x1)
    {
        g.setColour (accent.withAlpha (0.85f));
        g.drawText (t, x0, 76, x1 - x0, 12, juce::Justification::centred);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        const int mid = (x0 + x1) / 2;
        g.fillRect (x0, 82, mid - 34 - x0, 1);
        g.fillRect (mid + 34, 82, x1 - mid - 34, 1);
    };
    section ("S H A P E", KX0, KX0 + 2 * KDX + KN);
    section ("C O L O U R", KX0 + 3 * KDX, KX0 + 5 * KDX + KN);

    // Captions / values
    for (int i = 0; i < 6; ++i)
    {
        const int cx = KX0 + i * KDX;
        const bool showVal = (i == dragKnob || i == hoverKnob);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (showVal ? accent : juce::Colour (0xe6ccd3e0));
        juce::String cap; for (auto ch : juce::String (kNames[i])) { cap << juce::String::charToString (ch) << " "; }
        g.drawText (showVal ? valueText (i) : cap.trimEnd(), cx - 20, KY + KN + 10, KN + 40, 16, juce::Justification::centred);
    }

    // Footer
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (0, H - 30, W, 1);
    g.setFont (juce::FontOptions (9.5f));
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawFittedText (pk ? pk->credit : juce::String ("soju looks for packs in Music/soju/Packs"), 20, H - 28, 540, 26, juce::Justification::centredLeft, 1);

    // FREAK drawer toggle pill
    {
        const bool active = expanded || proc.isFreakActive();
        auto fa = freakArea.toFloat();
        g.setColour (active ? accent.withAlpha (hoverFreak ? 0.30f : 0.20f) : juce::Colours::white.withAlpha (hoverFreak ? 0.12f : 0.05f));
        g.fillRoundedRectangle (fa, 5.0f);
        g.setColour (active ? accent.withAlpha (0.85f) : juce::Colours::white.withAlpha (0.14f));
        g.drawRoundedRectangle (fa.reduced (0.5f), 5.0f, 1.0f);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.setColour (active ? juce::Colours::white : juce::Colours::white.withAlpha (0.72f));
        g.drawText (expanded ? juce::String::fromUTF8 ("FREAK \xe2\x96\xb4") : juce::String::fromUTF8 ("FREAK \xe2\x96\xbe"),
                    freakArea, juce::Justification::centred);
    }

    // Tempo sync pill
    {
        const bool on = proc.syncOn();
        const bool loops = proc.patchHasLoops();
        auto a = syncArea.toFloat();
        g.setColour (juce::Colours::white.withAlpha (hoverSync ? 0.10f : 0.05f));
        g.fillRoundedRectangle (a, 5);
        g.setColour ((on ? accent : juce::Colours::white).withAlpha (on ? (loops ? 1.0f : 0.55f) : 0.35f));
        g.fillEllipse (a.getX() + 8, a.getCentreY() - 3, 6, 6);
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        juce::String t = on ? "SYNC  " : "SYNC OFF  ";
        t << (proc.tempoFromHost() ? juce::String (proc.tempo(), 1) + " BPM" : juce::String ("no host tempo"));
        g.setColour (juce::Colours::white.withAlpha (on ? 0.8f : 0.4f));
        g.drawText (t, syncArea.withTrimmedLeft (20), juce::Justification::centredLeft);
    }

    if (expanded)
        paintDrawer (g);
}

void Panel::paintDrawer (juce::Graphics& g)
{
    const auto accent = look.accent;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff12141a), 0, (float) kDrawerY, juce::Colour (0xff0c0d11), 0, (float) H_EXP, false));
    g.fillRect (0, kDrawerY, W, H_EXP - kDrawerY);
    g.setColour (accent.withAlpha (0.45f));
    g.fillRect (0, kDrawerY, W, 1);

    for (int i = 0; i < 4; ++i)
        drawPill (g, tabRect (i), kTabNames[i], activeTab == i, accent, 10.0f);

    // Compact OLED readout strip
    auto oled = juce::Rectangle<float> (496, (float) kTabY, 292, (float) kTabH);
    g.setColour (juce::Colour (0xff07080b));
    g.fillRoundedRectangle (oled, 4.0f);
    g.setColour (accent.withAlpha (0.35f));
    g.drawRoundedRectangle (oled, 4.0f, 1.0f);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (accent);

    juce::String oledText;
    if (activeTab == 0)
        oledText = "ENGINE: " + juce::String (kEngineNames[juce::jlimit (0, 4, getParamChoice ("mf_engine"))]).toUpperCase();
    else if (activeTab == 1)
    {
        static const char* ft[3] = { "LP 12dB", "BP 12dB", "HP 12dB" };
        oledText = juce::String (ft[juce::jlimit (0, 2, getParamChoice ("mf_ftype"))]) + "  |  RES "
                   + juce::String (juce::roundToInt (kRes.getValue())) + "%";
    }
    else if (activeTab == 2)
        oledText = matrixGrid.readoutText();
    else
        oledText = getBoolParam ("mf_arp")
            ? ("ARP ON  |  SEED #" + juce::String (getParamInt ("mf_adice")) + "  |  SPICE " + juce::String (juce::roundToInt (kArpSpice.getValue())) + "%")
            : "ARP BYPASSED";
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

void Panel::paintEngineTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    const int eng = juce::jlimit (0, 4, getParamChoice ("mf_engine"));
    static const char* engShort[5] = { "CLASSIC", "SAMPLE", "SCAN", "CLOUD", "HIT" };
    static const char* vmodes[4]   = { "POLY", "PARA", "MONO", "UNISON" };

    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (accent.withAlpha (0.85f));
    g.drawText ("SAMPLER / GRANULAR ENGINE", 24, 322, 340, 16, juce::Justification::centredLeft);
    for (int i = 0; i < 5; ++i)
        drawPill (g, engineBtnRect (i), engShort[i], eng == i, accent);

    // Dynamic engine param captions
    static const char* pLabels[5][3] = {
        { "---", "---", "---" },
        { "START", "LENGTH", "LOOP/FADE" },
        { "SCAN", "SIZE", "CHAOS" },
        { "POSITION", "DENSITY", "SPREAD" },
        { "START", "RATE", "DECAY" }
    };
    const juce::Slider* pKnobs[3] = { &kP1, &kP2, &kP3 };
    for (int i = 0; i < 3; ++i)
    {
        const auto b = pKnobs[i]->getBounds();
        g.setColour (eng == 0 ? juce::Colours::white.withAlpha (0.28f) : juce::Colour (0xe0ccd3e0));
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText (pLabels[eng][i], b.getX() - 16, b.getBottom() + 2, b.getWidth() + 32, 14, juce::Justification::centred);
        g.setColour (accent.withAlpha (eng == 0 ? 0.25f : 0.8f));
        g.setFont (juce::FontOptions (9.0f));
        g.drawText (juce::String (juce::roundToInt (pKnobs[i]->getValue())) + "%", b.getX() - 16, b.getBottom() + 14, b.getWidth() + 32, 12, juce::Justification::centred);
    }

    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRect (24, 396, 372, 1);

    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("VOICE MODE", 24, 408, 200, 16, juce::Justification::centredLeft);
    const int vm = juce::jlimit (0, 3, getParamChoice ("mf_vmode"));
    for (int i = 0; i < 4; ++i)
        drawPill (g, vmodeBtnRect (i), vmodes[i], vm == i, accent);

    // Glide caption
    const auto gb = kGlide.getBounds();
    g.setColour (juce::Colour (0xe0ccd3e0));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("GLIDE", gb.getX() - 12, gb.getBottom() + 2, gb.getWidth() + 24, 14, juce::Justification::centred);
    const float gs = glideTimeSec ((float) kGlide.getValue() / 100.0f);
    g.setColour (accent.withAlpha (0.8f));
    g.drawText (gs <= 0.001f ? juce::String ("OFF") : juce::String (juce::roundToInt (gs * 1000.0f)) + " ms",
                gb.getX() - 12, gb.getBottom() + 14, gb.getWidth() + 24, 12, juce::Justification::centred);

    // Octave stepper
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("OCTAVE", 674, 408, 100, 16, juce::Justification::centred);
    drawPill (g, octMinusRect(), "-", false, accent, 12.0f);
    drawPill (g, octPlusRect(), "+", false, accent, 12.0f);
    const int oct = getParamInt ("mf_oct");
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ((oct > 0 ? "+" : "") + juce::String (oct), 702, 428, 44, 26, juce::Justification::centred);

    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.setFont (juce::FontOptions (9.5f));
    g.drawText (eng == 0 ? "Classic mode keeps original soju rompler playback + tempo sync." : "Tip: modulate P1 / P2 / P3 from the MATRIX tab.",
                24, 494, 764, 20, juce::Justification::centredLeft);
}

void Panel::paintFilterModTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    auto drawLabel = [&] (const juce::Slider& s, const char* lbl, const juce::String& val)
    {
        const auto b = s.getBounds();
        g.setColour (juce::Colour (0xe0ccd3e0));
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.drawText (lbl, b.getX() - 10, b.getBottom() + 2, b.getWidth() + 20, 13, juce::Justification::centred);
        g.setColour (accent.withAlpha (0.85f));
        g.drawText (val, b.getX() - 10, b.getBottom() + 14, b.getWidth() + 20, 12, juce::Justification::centred);
    };

    // Filter column
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("12dB SVF FILTER", 24, 322, 180, 16, juce::Justification::centredLeft);
    const int ft = getParamChoice ("mf_ftype");
    static const char* ftN[3] = { "LP", "BP", "HP" };
    for (int i = 0; i < 3; ++i) drawPill (g, ftypeBtnRect (i), ftN[i], ft == i, accent);
    drawLabel (kRes, "RES", juce::String (juce::roundToInt (kRes.getValue())) + "%");
    drawLabel (kFEnv, "ENV AMT", (kFEnv.getValue() >= 0 ? "+" : "") + juce::String (juce::roundToInt (kFEnv.getValue())) + "%");

    // Dividers
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillRect (212, 322, 1, 184);
    g.fillRect (532, 322, 1, 184);

    // Cycling Env column
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("CYCLING ENVELOPE", 232, 322, 260, 16, juce::Justification::centredLeft);
    const int cm = getParamChoice ("mf_cmode");
    static const char* cmN[3] = { "ENV", "RUN", "LOOP" };
    for (int i = 0; i < 3; ++i) drawPill (g, cmodeBtnRect (i), cmN[i], cm == i, accent);
    drawLabel (kCRise, "RISE", juce::String (juce::roundToInt (cycTimeSec ((float) kCRise.getValue() / 100.0f) * 1000.0f)) + "ms");
    drawLabel (kCFall, "FALL", juce::String (juce::roundToInt (cycTimeSec ((float) kCFall.getValue() / 100.0f) * 1000.0f)) + "ms");
    drawLabel (kCShape, "SHAPE", juce::String (juce::roundToInt (kCShape.getValue())) + "%");
    drawLabel (kCAmt, "AMT", juce::String (juce::roundToInt (kCAmt.getValue())) + "%");

    // LFO column
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("LFO", 544, 322, 120, 16, juce::Justification::centredLeft);
    const int ls = getParamChoice ("mf_lshape");
    static const char* lsN[6] = { "SINE", "TRI", "SAW", "SQR", "S&H", "RND" };
    for (int i = 0; i < 6; ++i) drawPill (g, lshapeBtnRect (i), lsN[i], ls == i, accent, 9.0f);
    const bool lsync = getBoolParam ("mf_lsync");
    drawPill (g, lsyncBtnRect(), lsync ? "SYNC ON" : "FREE", lsync, accent, 9.5f);
    const float lr = (float) kLRate.getValue() / 100.0f;
    const juce::String lrText = lsync ? juce::String (kLfoSyncLabels[lfoSyncIndex (lr)]) : (juce::String (lfoRateHz (lr), 2) + " Hz");
    drawLabel (kLRate, "RATE", lrText);
}

void Panel::paintMatrixTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("5x7 MODULATION MATRIX  (LIVE LEDs)", 24, 318, 420, 18, juce::Justification::centredLeft);
    drawPill (g, matrixClearRect(), "CLEAR ALL", false, accent, 9.5f);
}

void Panel::paintArpTab (juce::Graphics& g)
{
    const auto accent = look.accent;
    const bool arpOn = getBoolParam ("mf_arp");
    const bool holdOn = getBoolParam ("mf_ahold");
    drawPill (g, arpOnRect(), arpOn ? "ARP: ON" : "ARP: OFF", arpOn, accent, 10.5f);
    drawPill (g, arpHoldRect(), "HOLD", holdOn, accent, 10.0f);

    // Octaves stepper
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("OCTAVES", 366, 322, 98, 16, juce::Justification::centred);
    drawPill (g, arpOctMinusRect(), "-", false, accent, 12.0f);
    drawPill (g, arpOctPlusRect(), "+", false, accent, 12.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (juce::String (getParamInt ("mf_aoct")), 394, 344, 42, 28, juce::Justification::centred);

    // Mode
    g.setColour (accent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("PATTERN MODE", 24, 384, 240, 16, juce::Justification::centredLeft);
    const int am = getParamChoice ("mf_amode");
    static const char* amN[4] = { "UP", "ORDER", "RANDOM", "PATTERN" };
    for (int i = 0; i < 4; ++i) drawPill (g, arpModeRect (i), amN[i], am == i, accent, 9.5f);

    // Rate
    g.setColour (accent.withAlpha (0.85f));
    g.drawText ("TEMPO DIVISION", 24, 442, 240, 16, juce::Justification::centredLeft);
    const int ar = getParamChoice ("mf_arate");
    for (int i = 0; i < 6; ++i) drawPill (g, arpRateRect (i), kArpRateNames[i], ar == i, accent, 9.5f);

    // Gate & Spice labels
    auto drawLabel = [&] (const juce::Slider& s, const char* lbl, const juce::String& val)
    {
        const auto b = s.getBounds();
        g.setColour (juce::Colour (0xe0ccd3e0));
        g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
        g.drawText (lbl, b.getX() - 10, b.getBottom() + 2, b.getWidth() + 20, 14, juce::Justification::centred);
        g.setColour (accent.withAlpha (0.85f));
        g.drawText (val, b.getX() - 10, b.getBottom() + 15, b.getWidth() + 20, 12, juce::Justification::centred);
    };
    drawLabel (kArpGate, "GATE", juce::String (juce::roundToInt (kArpGate.getValue())) + "%");
    drawLabel (kArpSpice, "SPICE", juce::String (juce::roundToInt (kArpSpice.getValue())) + "%");

    // Dice button
    drawPill (g, diceBtnRect(), "DICE\n#" + juce::String (getParamInt ("mf_adice")), true, accent, 11.0f);

    // 8-step activity LED strip
    const int step = proc.getArpStep() & 7;
    for (int i = 0; i < 8; ++i)
    {
        const bool lit = arpOn && (i == step);
        auto lr = juce::Rectangle<float> (492.0f + (float) i * 36.0f, 488.0f, 26.0f, 8.0f);
        g.setColour (lit ? accent : juce::Colours::white.withAlpha (0.10f));
        g.fillRoundedRectangle (lr, 3.0f);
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

    // Top panel hit targets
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

    // Tabs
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
