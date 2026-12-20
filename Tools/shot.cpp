#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/Plugin/PluginProcessor.h"
#include "../Source/Plugin/PluginEditor.h"
#include <iostream>

#if JUCE_WINDOWS
 #include <windows.h>
 #include <shellapi.h>
#endif

static bool savePng (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk()) return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream (img, os);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    juce::String outDir = "D:/work/moog/build/out";
    if (argc > 1) outDir = juce::String (argv[1]);
    juce::File dir (outDir);
    dir.createDirectory();

    MoogProcessor proc;
    proc.prepareToPlay (48000.0, 512);

    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1920, 840);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("moog_ui.png");
        std::cout << "snapshot " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }

    proc.loadPatch (16); // C1 BRASS SECTION
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1920, 840);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("moog_ui_brass.png");
        std::cout << "snapshot2 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }

    proc.loadPatch (0); // A1 FAT BASS
    proc.uiNoteOn (36);
    {
        juce::AudioBuffer<float> audio (2, 512);
        juce::MidiBuffer midi;
        for (int i = 0; i < 24; ++i) { audio.clear(); proc.processBlock (audio, midi); }
    }
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1920, 840);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("moog_ui_keys.png");
        std::cout << "snapshot3 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }
    proc.uiAllNotesOff();

    // Extended-controls drawer snapshot.
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1920, 840);
        if (auto* editor = dynamic_cast<MoogEditor*> (ed.get()))
            editor->setExtOpen (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = dir.getChildFile ("moog_ui_ext.png");
        std::cout << "snapshot4 " << (savePng (img, f) ? "ok" : "FAILED") << " " << f.getFullPathName() << std::endl;
    }
    return 0;
}