// Headless 2x UI snapshot renderer: soju_ui_snap
// Saves compact + all 4 expanded drawer tabs to /tmp/soju_ui_*.png for visual verification.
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

    // Load Bass Legends -> MM Ragga if available
    const auto& packs = proc.packFolders();
    for (int i = 0; i < (int) packs.size(); ++i)
    {
        if (packs[(size_t) i].getFileName().containsIgnoreCase ("Bass Legends"))
        {
            proc.selectPack (i, 0, true);
            break;
        }
    }
    juce::AudioBuffer<float> blk (2, 256);
    for (int i = 0; i < 40; ++i)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
        juce::MidiBuffer m;
        proc.processBlock (blk, m);
    }

    // Play a chord so live meters, voice counter, and playhead show real state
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

    // Configure showcase MicroFreak values so widgets read vividly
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
    setP (proc, "mf_cmode", 2.0f); // Loop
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

    // Run a few more blocks so modulators show live activity
    for (int i = 0; i < 8; ++i)
    {
        juce::MidiBuffer m;
        proc.processBlock (blk, m);
    }

    soju::SojuEditor ed (proc);

    ed.setDrawerStateForTests (false, 0);
    saveSnap (ed, "/tmp/soju_ui_compact.png");

    ed.setDrawerStateForTests (true, 0);
    saveSnap (ed, "/tmp/soju_ui_engine.png");

    ed.setDrawerStateForTests (true, 1);
    saveSnap (ed, "/tmp/soju_ui_filter.png");

    ed.setDrawerStateForTests (true, 2);
    saveSnap (ed, "/tmp/soju_ui_matrix.png");

    ed.setDrawerStateForTests (true, 3);
    saveSnap (ed, "/tmp/soju_ui_arp.png");

    return 0;
}
