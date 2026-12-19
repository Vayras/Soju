// Headless 2x UI snapshot renderer: soju_ui_snap
// Saves all 3 matte-black Arturia tabs + second pack accent to /tmp/soju_arturia_*.png.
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

    ed.setTabForTests (0);
    saveSnap (ed, "/tmp/soju_arturia_matrix.png");

    ed.setTabForTests (1);
    saveSnap (ed, "/tmp/soju_arturia_mod.png");

    ed.setTabForTests (2);
    saveSnap (ed, "/tmp/soju_arturia_arp.png");

    // Also render Classic mode showing START / FINE / TILT + dynamic matrix headers
    setP (proc, "mf_engine", 0.0f);
    setP (proc, "mf_p1", 32.0f);
    setP (proc, "mf_p2", 62.0f);
    setP (proc, "mf_p3", 73.0f);
    ed.setTabForTests (0);
    saveSnap (ed, "/tmp/soju_arturia_classic.png");

    // Also render Bass Legends amber accent on default Matrix tab
    if (blIdx >= 0 && blIdx != drIdx)
    {
        proc.selectPack (blIdx, 0, false);
        for (int i = 0; i < 30; ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            juce::MidiBuffer m;
            proc.processBlock (blk, m);
        }
        ed.setTabForTests (0);
        saveSnap (ed, "/tmp/soju_arturia_amber.png");
    }

    return 0;
}
