#include "PluginEditor.h"

namespace soju
{
static const char* kIds[6] = { "tone", "attack", "release", "motion", "echo", "space" };
static const char* kNames[6] = { "TONE", "ATTACK", "RELEASE", "MOTION", "ECHO", "SPACE" };
static constexpr int KN = 84, KY = 96, KX0 = 44, KDX = 128;

void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const auto c = r.getCentre();
    const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f - 2.0f;
    const float ang = a0 + pos * (a1 - a0);
    juce::Path track; track.addCentredArc (c.x, c.y, R, R, 0, a0, a1, true);
    g.setColour (juce::Colours::white.withAlpha (0.09f));
    g.strokePath (track, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.002f)
    {
        juce::Path val; val.addCentredArc (c.x, c.y, R, R, 0, a0, ang, true);
        g.setColour (accent.withAlpha (s.isMouseOverOrDragging() ? 0.28f : 0.16f));
        g.strokePath (val, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (val, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float rb = R - 9.0f;
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - rb - 1.5f, c.y - rb + 0.5f, (rb + 1.5f) * 2, (rb + 1.5f) * 2);
    juce::ColourGradient body (juce::Colour (0xff35373d), c.x, c.y - rb, juce::Colour (0xff1b1c20), c.x, c.y + rb, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (c.x - rb + 0.5f, c.y - rb + 0.5f, rb * 2 - 1, rb * 2 - 1, 1.0f);
    const auto dir = juce::Point<float> (std::sin (ang), -std::cos (ang));
    g.setColour (juce::Colour (0xfff2f3f5));
    g.drawLine (juce::Line<float> (c + dir * (rb * 0.35f), c + dir * (rb - 4.0f)), 2.6f);
}

Panel::Panel (SojuProcessor& p) : proc (p)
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
    setSize (W, H);
    refresh();
    startTimerHz (10);
}

Panel::~Panel()
{
    for (auto& k : knobs) k.setLookAndFeel (nullptr);
}

void Panel::refresh()
{
    if (auto* pk = proc.currentPack())
        look.accent = pk->accent;
    for (auto& k : knobs) k.repaint();
    repaint();
}

void Panel::timerCallback()
{
    auto nm = proc.currentPatchName() + (proc.isLoading() ? "*" : "");
    if (nm != shownName) { shownName = nm; refresh(); }
    const float t = proc.tempoFromHost() ? proc.tempo() : 0.0f;
    if (t != shownTempo || proc.syncOn() != shownSync || proc.patchHasLoops() != shownLoops)
    {
        shownTempo = t; shownSync = proc.syncOn(); shownLoops = proc.patchHasLoops();
        repaint (syncArea.expanded (4));
    }
}

void Panel::resized()
{
    for (int i = 0; i < 6; ++i)
        knobs[(size_t) i].setBounds (KX0 + i * KDX, KY, KN, KN);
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
    // background
    if (pk != nullptr && pk->background.isValid())
        g.drawImage (pk->background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
    else
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff131519), 0, 0, juce::Colour (0xff0b0c0f), 0, (float) H, false));
        g.fillAll();
        juce::ColourGradient glow (accent.withAlpha (0.10f), W * 0.5f, KY + KN * 0.55f, accent.withAlpha (0.0f), W * 0.5f + W * 0.55f, KY + KN * 0.55f, true);
        g.setGradientFill (glow); g.fillAll();
        g.setColour (juce::Colours::white.withAlpha (0.035f));
        for (int y = 68; y < H; y += 8)
            for (int x = 4; x < W; x += 8)
                g.fillRect ((float) x, (float) y, 0.8f, 0.8f);
    }
    // header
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
    const juce::String cat = (pk && idx < (int) pk->patches.size()) ? pk->patches[(size_t) idx].category.toUpperCase() : juce::String();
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
    // arrows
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
    // section labels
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
    // captions / values
    for (int i = 0; i < 6; ++i)
    {
        const int cx = KX0 + i * KDX;
        const bool showVal = (i == dragKnob || i == hoverKnob);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.setColour (showVal ? accent : juce::Colour (0xe6ccd3e0));
        juce::String cap; for (auto ch : juce::String (kNames[i])) { cap << juce::String::charToString (ch) << " "; }
        g.drawText (showVal ? valueText (i) : cap.trimEnd(), cx - 20, KY + KN + 10, KN + 40, 16, juce::Justification::centred);
    }
    // footer
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRect (0, H - 30, W, 1);
    g.setFont (juce::FontOptions (9.5f));
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawFittedText (pk ? pk->credit : juce::String ("soju looks for packs in Music/soju/Packs"), 20, H - 28, W - 170, 26, juce::Justification::centredLeft, 1);
    // tempo sync: loops follow the host tempo and lock to its bar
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
}

void Panel::mouseMove (const juce::MouseEvent& e)
{
    auto p = e.getEventRelativeTo (this).getPosition();
    int hk = -1;
    for (int i = 0; i < 6; ++i) if (knobs[(size_t) i].getBounds().contains (p)) hk = i;
    const bool hn = nameArea.contains (p), hp = packArea.contains (p), hs = syncArea.contains (p);
    if (hk != hoverKnob || hn != hoverName || hp != hoverPack || hs != hoverSync) { hoverKnob = hk; hoverName = hn; hoverPack = hp; hoverSync = hs; repaint(); }
}

void Panel::mouseUp (const juce::MouseEvent& e)
{
    if (e.eventComponent != this) return;
    auto p = e.getPosition();
    if (prevArea.contains (p)) proc.stepPatch (-1);
    else if (nextArea.contains (p)) proc.stepPatch (1);
    else if (nameArea.contains (p)) showPatchMenu();
    else if (packArea.contains (p)) showPackMenu();
    else if (syncArea.contains (p)) { proc.toggleSync(); repaint(); }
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
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (nameArea)),
                        [this] (int r) { if (r > 0) proc.selectPatch (r - 1); });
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
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (packArea)),
                        [this] (int r)
                        {
                            if (r == 10000) defaultPacksFolder().revealToUser();
                            else if (r > 0) proc.selectPack (r - 1, 0, true);
                        });
}

SojuEditor::SojuEditor (SojuProcessor& p) : AudioProcessorEditor (p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    proc.onPatchChanged = [this] { panel.refresh(); };
    setResizable (true, true);
    setResizeLimits (Panel::W * 3 / 4, Panel::H * 3 / 4, Panel::W * 2, Panel::H * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) Panel::W / Panel::H);
    setSize (Panel::W, Panel::H);
}

SojuEditor::~SojuEditor() { proc.onPatchChanged = nullptr; }

void SojuEditor::resized()
{
    const float s = (float) getWidth() / (float) Panel::W;
    panel.setTransform (juce::AffineTransform::scale (s));
}
} // namespace soju
