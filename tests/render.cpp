// Offline render test: soju_render <packIndex> <patchIndex> <out.wav> <note> [note...]
// Plays each note for 2 s (+1.5 s release) at velocity 100 through the real processor.
#include "../Source/PluginProcessor.h"
#include <juce_events/juce_events.h>

struct FakeHead : juce::AudioPlayHead
{
    double bpm = 120, ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 5) { std::puts ("usage: soju_render pack patch out.wav note..."); return 1; }
    soju::SojuProcessor p;
    p.selectPack (std::atoi (argv[1]), std::atoi (argv[2]), true);
    p.prepareToPlay (44100, 512);
    for (int i = 0; i < 150; ++i)   // loader runs on its own thread; the swap happens inside processBlock
    {
        juce::Thread::sleep (20);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; p.processBlock (b, m);
    }
    std::printf ("patch: %s\n", p.currentPatchName().toRawUTF8());
    if (std::getenv ("SOJU_DRY"))
        for (auto* id : { "space", "echo", "motion" })
            if (auto* prm = p.params.getParameter (id)) prm->setValueNotifyingHost (0.0f);
    p.prepareToPlay (44100.0, 512);
    FakeHead head;
    const bool useHead = std::getenv ("SOJU_BPM") != nullptr;
    if (useHead) { head.bpm = std::atof (std::getenv ("SOJU_BPM")); p.setPlayHead (&head); }
    juce::AudioBuffer<float> blk (2, 512), all (2, 0);
    std::vector<float> L, R;
    for (int a = 4; a < argc; ++a)
    {
        const int note = std::atoi (argv[a]);
        const double hold = std::getenv ("SOJU_HOLD") ? std::atof (std::getenv ("SOJU_HOLD")) : 2.0;
        const int on = (int) (hold * 44100), total = (int) ((hold + 1.5) * 44100);
        for (int pos = 0; pos < total; pos += 512)
        {
            juce::MidiBuffer m;
            if (pos == 0) m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (std::getenv ("SOJU_VEL") ? std::atoi (std::getenv ("SOJU_VEL")) : 100)), 0);
            if (pos <= on && on < pos + 512) m.addEvent (juce::MidiMessage::noteOff (1, note), on - pos);
            p.processBlock (blk, m);
            head.ppq += 512.0 / 44100.0 * head.bpm / 60.0;
            for (int s = 0; s < 512; ++s) { L.push_back (blk.getSample (0, s)); R.push_back (blk.getSample (1, s)); }
        }
    }
    juce::AudioBuffer<float> out (2, (int) L.size());
    out.copyFrom (0, 0, L.data(), (int) L.size()); out.copyFrom (1, 0, R.data(), (int) R.size());
    juce::WavAudioFormat wav;
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]));
    f.deleteFile();
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), 44100, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
    std::printf ("wrote %d frames\n", out.getNumSamples());
    return 0;
}
