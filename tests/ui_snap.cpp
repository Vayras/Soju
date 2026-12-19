// Headless 2x UI snapshot renderer: soju_ui_snap
// Render the compact panel, all three tabs and the preset browser.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_events/juce_events.h>
#include <cstdio>

static void saveSnap (soju::SojuEditor& ed, const char* path)
{
    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 2.0f);
    juce::File f (path);
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat png;
    if (png.writeImageToStream (img, os))
        std::printf ("saved %s (%dx%d)\n", path, img.getWidth(), img.getHeight());
    else
        std::printf ("FAILED %s\n", path);
}

static void setP (soju::SojuProcessor& p, const char* id, float val)
{
    if (auto* prm = p.params.getParameter (id))
        prm->setValueNotifyingHost (prm->convertTo0to1 (val));
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    soju::SojuProcessor proc;
    proc.prepareToPlay (44100.0, 256);

    // Capture startup before selecting the demo pack, which already has purple metadata.
    {
        soju::SojuEditor startup (proc);
        for (int i = 0; i < 8; ++i)
            juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
        saveSnap (startup, "/tmp/soju_startup.png");
    }

    const auto& packs = proc.packFolders();
    int drIdx = -1, blIdx = -1;
    for (int i = 0; i < (int) packs.size(); ++i)
    {
        const auto nm = packs[(size_t) i].getFileName();
        if (nm.containsIgnoreCase ("Distorted Reality")) drIdx = i;
        if (nm.containsIgnoreCase ("Bass Legends")) blIdx = i;
    }
    if (drIdx >= 0) proc.selectPack (drIdx, 0, true);
    else if (blIdx >= 0) proc.selectPack (blIdx, 0, true);

    juce::AudioBuffer<float> blk (2, 256);
    for (int i = 0; i < 40; ++i)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        juce::MidiBuffer m;
        proc.processBlock (blk, m);
    }

    for (int i = 0; i < 6; ++i)
    {
        juce::MidiBuffer m;
        if (i == 0)
        {
            m.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 108), 0);
            m.addEvent (juce::MidiMessage::noteOn (1, 55, (juce::uint8) 96), 0);
            m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 102), 0);
        }
        proc.processBlock (blk, m);
    }

    setP (proc, "tone", 68.0f);
    setP (proc, "attack", 12.0f);
    setP (proc, "release", 38.0f);
    setP (proc, "motion", 28.0f);
    setP (proc, "echo", 18.0f);
    setP (proc, "space", 32.0f);
    setP (proc, "mf_engine", 2.0f); // Scan Grains
    setP (proc, "mf_p1", 26.0f);
    setP (proc, "mf_p2", 58.0f);
    setP (proc, "mf_p3", 42.0f);
    setP (proc, "mf_playdir", 2.0f); // Ping-Pong
    setP (proc, "mf_polyfilt", 1.0f); // POLY filter
    setP (proc, "mf_dmode", 1.0f); // Fold
    setP (proc, "mf_drive", 38.0f);
    setP (proc, "mf_glide", 24.0f);
    setP (proc, "mf_ftype", 0.0f);
    setP (proc, "mf_res", 48.0f);
    setP (proc, "mf_fenv", 42.0f);
    setP (proc, "mf_cmode", 2.0f);
    setP (proc, "mf_crise", 24.0f);
    setP (proc, "mf_cfall", 56.0f);
    setP (proc, "mf_cshape", 32.0f);
    setP (proc, "mf_camt", 85.0f);
    setP (proc, "mf_lshape", 0.0f);
    setP (proc, "mf_lrate", 55.0f);
    setP (proc, "mod_0_4", 65.0f);
    setP (proc, "mod_1_1", -42.0f);
    setP (proc, "mod_2_0", 18.0f);
    setP (proc, "mod_2_4", 54.0f);
    setP (proc, "mod_3_5", -35.0f);
    setP (proc, "mod_4_6", 48.0f);
    setP (proc, "mf_arp", 1.0f);
    setP (proc, "mf_aoct", 2.0f);
    setP (proc, "mf_aspice", 55.0f);
    setP (proc, "mf_adice", 427.0f);

    for (int i = 0; i < 8; ++i)
    {
        juce::MidiBuffer m;
        proc.processBlock (blk, m);
    }

    soju::SojuEditor ed (proc);
    for (int i = 0; i < 4; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (40);

    saveSnap (ed, "/tmp/soju_compact.png");
    ed.setTabForTests (0);
    saveSnap (ed, "/tmp/soju_redesign_matrix.png");

    ed.setTabForTests (1);
    saveSnap (ed, "/tmp/soju_redesign_mod.png");

    ed.setTabForTests (2);
    saveSnap (ed, "/tmp/soju_redesign_arp.png");

    ed.setBrowserOpenForTests (true, 1); // ALL packs
    saveSnap (ed, "/tmp/soju_redesign_browser_all.png");

    ed.setBrowserOpenForTests (true, 3); // USER tab
    saveSnap (ed, "/tmp/soju_redesign_browser_user.png");

    for (int width : { 660, 880, 1100, 1760 })
    {
        ed.setTabForTests (-1);
        const auto fits = [&] (int height)
        {
            return ed.getWidth() == width && ed.getHeight() == juce::roundToInt (double (width) * height / soju::Panel::W);
        };
        ed.setSize (width, juce::roundToInt (double (width) * soju::Panel::compactH / soju::Panel::W));
        ed.setBrowserOpenForTests (true, 0);
        if (! fits (soju::Panel::H)) return 2;
        ed.setBrowserOpenForTests (false);
        if (! fits (soju::Panel::compactH)) return 3;
        for (int tab = 0; tab < 3; ++tab)
        {
            ed.setTabForTests (tab);
            if (! fits (soju::Panel::H)) return 4;
            ed.setTabForTests (-1);
            if (! fits (soju::Panel::compactH)) return 5;
        }
    }
    return 0;
}
