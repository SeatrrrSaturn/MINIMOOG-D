// Minimal VST3 GUI host: loads the installed plugin, opens its real editor in a
// small window, snapshots what the host actually displays, then exits.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include <cstdlib>

#if JUCE_WINDOWS
 #include <windows.h>
#endif

static bool savePng (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk()) return false;
    juce::PNGImageFormat png;
    return png.writeImageToStream (img, os);
}

#if JUCE_WINDOWS
// Grabs the real pixels of a top-level window (including native child views) into a PNG.
static bool saveScreenRect (HWND hwnd, const juce::File& f)
{
    RECT r {};
    if (! GetWindowRect (hwnd, &r)) return false;
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return false;
    HDC screen = GetDC (nullptr);
    HDC mem = CreateCompatibleDC (screen);
    BITMAPINFO bmi {};
    bmi.bmiHeader.biSize = sizeof (BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection (mem, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject (mem, bmp);
    const BOOL ok = BitBlt (mem, 0, 0, w, h, screen, r.left, r.top, SRCCOPY | CAPTUREBLT);
    juce::Image img (juce::Image::ARGB, w, h, true);
    if (ok && bits != nullptr)
    {
        const uint8_t* src = static_cast<const uint8_t*> (bits);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y)
        {
            for (int x = 0; x < w; ++x)
                bd.setPixelColour (x, y, juce::Colour::fromRGB (src[x * 4 + 2], src[x * 4 + 1], src[x * 4 + 0]));
            src += w * 4;
        }
    }
    SelectObject (mem, old);
    DeleteObject (bmp);
    DeleteDC (mem);
    ReleaseDC (nullptr, screen);
    return ok && savePng (img, f);
}
#endif

int main (int argc, char** argv)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;

    juce::String path = "C:/Program Files/Common Files/VST3/MoogPlugin.vst3";
    juce::String outPath;
    int seconds = 5;
    for (int i = 1; i < argc; ++i)
    {
        juce::String a = juce::String::fromUTF8 (argv[i]);
        if (a == "--out" && i + 1 < argc) outPath = juce::String::fromUTF8 (argv[++i]);
        else if (a == "--seconds" && i + 1 < argc) seconds = juce::String::fromUTF8 (argv[++i]).getIntValue();
        else path = a;
    }

    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> descs;
    format.findAllTypesForFile (descs, path);
    if (descs.isEmpty()) { printf ("FAIL: no plugin types found in %s\n", path.toRawUTF8()); return 1; }
    auto* d = descs[0];
    printf ("minihost: %s | %s\n", d->name.toRawUTF8(), path.toRawUTF8());

    juce::String err;
    std::unique_ptr<juce::AudioPluginInstance> inst;
    bool done = false;
    format.createPluginInstanceAsync (*d, 48000.0, 256,
        [&] (std::unique_ptr<juce::AudioPluginInstance> p, const juce::String& e)
        {
            inst = std::move (p); err = e; done = true;
        });
    for (int i = 0; i < 400 && ! done; ++i)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    if (! done || inst == nullptr)
    {
        printf ("FAIL: createPluginInstance: %s\n", done ? err.toRawUTF8() : "timeout");
        return 2;
    }

    inst->enableAllBuses();
    inst->prepareToPlay (48000.0, 256);

    if (! inst->hasEditor()) { printf ("FAIL: plugin has no editor\n"); return 3; }

    juce::DocumentWindow win ("Moog MiniHost - " + inst->getName(),
                              juce::Colours::black, juce::DocumentWindow::allButtons);
    win.setUsingNativeTitleBar (true);

    juce::AudioProcessorEditor* ed = inst->createEditorIfNeeded();
    if (ed == nullptr)
    {
        for (int i = 0; i < 100 && ed == nullptr; ++i)
        {
            juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
            ed = inst->getActiveEditor();
        }
    }
    if (ed == nullptr) { printf ("FAIL: editor could not be created\n"); return 4; }

    printf ("editor created: %d x %d (resizable=%d)\n", ed->getWidth(), ed->getHeight(), (int) ed->isResizable());
    win.setContentNonOwned (ed, true);
    win.setResizable (ed->isResizable(), false);
    win.centreWithSize (ed->getWidth() + 16, ed->getHeight() + 39);
    win.setVisible (true);
    win.toFront (true);
   #if JUCE_WINDOWS
    SetWindowPos ((HWND) win.getWindowHandle(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetForegroundWindow ((HWND) win.getWindowHandle());
   #endif

    // let the real editor lay out and paint itself inside the host window
    juce::MessageManager::getInstance()->runDispatchLoopUntil (1200);
    printf ("editor in host: %d x %d\n", ed->getWidth(), ed->getHeight());
    printf ("screen bounds %d x %d, top window %p\n", win.getScreenBounds().getWidth(), win.getScreenBounds().getHeight(), win.getWindowHandle());

    if (outPath.isNotEmpty())
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        printf ("snapshot pixels: %d x %d\n", img.getWidth(), img.getHeight());
        juce::File f (outPath);
        f.getParentDirectory().createDirectory();
        printf ("snapshot %s %s\n", savePng (img, f) ? "ok" : "FAILED", f.getFullPathName().toRawUTF8());
       #if JUCE_WINDOWS
        auto screenFile = f.getSiblingFile (f.getFileNameWithoutExtension() + "_screen.png");
        printf ("screen grab %s %s\n", saveScreenRect ((HWND) win.getWindowHandle(), screenFile) ? "ok" : "FAILED", screenFile.getFullPathName().toRawUTF8());
       #endif
    }

    printf ("waiting %d s\n", seconds);
    for (int t = 0; t < seconds * 10; ++t)
        juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    printf ("wait done, closing\n");

    win.clearContentComponent();
    win.setVisible (false);
    printf ("window hidden\n");
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    printf ("pumping done\n");

    inst->releaseResources();
    printf ("released\n");
    inst.reset();
    printf ("minihost done\n");
    std::_Exit (0); // skip static teardown of the hosted VST3 module (avoids exit-time crash)
    return 0;
}
