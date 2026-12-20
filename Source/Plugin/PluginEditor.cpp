#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <cmath>
#include <functional>
#include <vector>
#include <array>

using namespace juce;
using namespace moog;

namespace
{
    constexpr float kW = 1920.0f;
    constexpr float kH = 840.0f;

    // ---- Cabinet / panel geometry (fixed 1920 x 840) ----
    constexpr float kTopBarH   = 36.0f;
    constexpr float kTopRailY  = 36.0f;
    constexpr float kTopRailH  = 26.0f;
    constexpr float kPanelX    = 26.0f;
    constexpr float kPanelY    = 62.0f;
    constexpr float kPanelW    = 1868.0f;
    constexpr float kPanelH    = 488.0f;
    constexpr float kLipY      = 550.0f;
    constexpr float kLipH      = 48.0f;
    constexpr float kKeyY      = 604.0f;
    constexpr float kKeyX      = 154.0f;
    constexpr float kKeyW      = 1730.0f;
    constexpr float kKeyH      = 222.0f;

    constexpr float kSep1      = 268.0f;
    constexpr float kSep2      = 748.0f;
    constexpr float kSep3      = 1208.0f;
    constexpr float kSep4      = 1634.0f;
    constexpr float kSep5      = 1822.0f;
    constexpr float kPanelR    = 1894.0f;

    // ---- Muted, hardware-derived palette ----
    const Colour cSilk        (0xfff1ede2);
    const Colour cSilkDim     (0xffc9c4b6);
    const Colour cKeyIvory    (0xffe6dcc3);
    const Colour cKeyIvoryLo  (0xffcfc4a8);
    const Colour cLedRed      (0xffff3a22);
    const Colour cLedOff      (0xff3a1410);

    enum class RockerTone { Orange, Blue, Black, Red };
    enum class KnobKind   { Continuous, RangeSel, WaveSel, Frequency };

    struct RockerPalette
    {
        Colour lite, mid, dark, deep;
    };

    RockerPalette rockerPalette (RockerTone t)
    {
        switch (t)
        {
            case RockerTone::Orange: return { Colour (0xffdf5a30), Colour (0xffc34422), Colour (0xff8c2d16), Colour (0xff521a0d) };
            case RockerTone::Red:    return { Colour (0xffd9482c), Colour (0xffb1341f), Colour (0xff7e2315), Colour (0xff45120b) };
            case RockerTone::Black:  return { Colour (0xff414448), Colour (0xff2b2d30), Colour (0xff151618), Colour (0xff070809) };
            case RockerTone::Blue:
            default:                 return { Colour (0xffa8c6ca), Colour (0xff82a7ae), Colour (0xff5d7f86), Colour (0xff354b51) };
        }
    }

    Font uiFont (float size, bool bold = false, bool black = false)
    {
        return Font (FontOptions (black ? "Arial Black" : "Arial", size, bold ? Font::bold : Font::plain));
    }

    float clampf (float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

    // Silkscreen text: warm off-white with a faint ink shadow. Multi-line safe.
    void silkText (Graphics& g, const String& text, float x, float y, float w, float h,
                   float fontSize, bool bold = true, Justification just = Justification::centred,
                   bool blackFace = false, float opacity = 1.0f)
    {
        StringArray lines;
        lines.addLines (text);
        if (lines.isEmpty()) return;
        const float lineH = fontSize * 1.17f;
        const float totalH = lineH * (float) lines.size();
        float ty = y + (h - totalH) * 0.5f;
        const Font f = uiFont (fontSize, bold, blackFace);
        for (const auto& line : lines)
        {
            const Rectangle<float> r (x, ty, w, lineH);
            g.setFont (f);
            g.setColour (Colour (0x88000000).withMultipliedAlpha (opacity));
            g.drawText (line, r.translated (0.7f, 1.0f), just, false);
            g.setColour (cSilk.withMultipliedAlpha (opacity));
            g.drawText (line, r, just, false);
            ty += lineH;
        }
    }

    // Procedural walnut cabinet texture: broad figuring + fine grain + pores.
    Image makeWoodTexture (int w, int h)
    {
        Image img (Image::ARGB, w, h, true);
        Graphics g (img);
        Random rng (0x57414c4e);

        g.setGradientFill (ColourGradient (Colour (0xff5a2d17), 0.0f, 0.0f,
                                           Colour (0xff2b1409), (float) w, (float) h, false));
        g.fillRect (0, 0, w, h);

        // Broad dark / warm figure bands.
        for (int i = 0; i < 26; ++i)
        {
            const float baseY = rng.nextFloat() * (float) h;
            const float amp = 8.0f + rng.nextFloat() * 34.0f;
            const float freq = 0.0015f + rng.nextFloat() * 0.004f;
            const float phase = rng.nextFloat() * 6.283f;
            Path p;
            for (int x = 0; x <= w; x += 14)
            {
                const float y = baseY + std::sin ((float) x * freq + phase) * amp
                              + std::sin ((float) x * freq * 2.3f + phase * 0.7f) * amp * 0.35f;
                if (x == 0) p.startNewSubPath ((float) x, y);
                else p.lineTo ((float) x, y);
            }
            g.setColour ((i % 2 == 0 ? Colour (0xffa25d32) : Colour (0xff120804))
                          .withAlpha (0.05f + rng.nextFloat() * 0.07f));
            g.strokePath (p, PathStrokeType (12.0f + rng.nextFloat() * 34.0f));
        }

        // Fine grain lines.
        for (int i = 0; i < 420; ++i)
        {
            const float baseY = rng.nextFloat() * (float) h;
            const float amp = 1.0f + rng.nextFloat() * 9.0f;
            const float freq = 0.004f + rng.nextFloat() * 0.012f;
            const float phase = rng.nextFloat() * 6.283f;
            Path p;
            for (int x = 0; x <= w; x += 10)
            {
                const float y = baseY + std::sin ((float) x * freq + phase) * amp
                              + std::sin ((float) x * freq * 3.1f + phase) * amp * 0.25f;
                if (x == 0) p.startNewSubPath ((float) x, y);
                else p.lineTo ((float) x, y);
            }
            const bool light = rng.nextBool();
            g.setColour ((light ? Colour (0xffbd7a49) : Colour (0xff130905))
                          .withAlpha (0.06f + rng.nextFloat() * 0.15f));
            g.strokePath (p, PathStrokeType (0.6f + rng.nextFloat() * 1.7f));
        }

        // Fine pores.
        for (int i = 0; i < 900; ++i)
        {
            const float x = rng.nextFloat() * (float) w;
            const float y = rng.nextFloat() * (float) h;
            const float len = 2.0f + rng.nextFloat() * 7.0f;
            g.setColour (Colour (0xff0d0603).withAlpha (0.08f + rng.nextFloat() * 0.12f));
            g.fillRect (x, y, len, 1.0f);
        }

        // Edge shading.
        g.setGradientFill (ColourGradient (Colour (0x88000000), 0.0f, 0.0f, Colour (0x00000000), 0.0f, 46.0f, false));
        g.fillRect (0, 0, w, 46);
        g.setGradientFill (ColourGradient (Colour (0x00000000), 0.0f, (float) h - 42.0f,
                                           Colour (0x99000000), 0.0f, (float) h, false));
        g.fillRect (0, h - 42, w, 42);
        g.setGradientFill (ColourGradient (Colour (0x66000000), 0.0f, 0.0f, Colour (0x00000000), 34.0f, 0.0f, false));
        g.fillRect (0, 0, 34, h);
        g.setGradientFill (ColourGradient (Colour (0x00000000), (float) w - 34.0f, 0.0f,
                                           Colour (0x77000000), (float) w, 0.0f, false));
        g.fillRect (w - 34, 0, 34, h);
        return img;
    }

    // Wrinkle-finish black cast aluminium panel texture.
    Image makePanelTexture (int w, int h)
    {
        Image img (Image::ARGB, w, h, true);
        Graphics g (img);
        Random rng (0x50414e4c);

        g.setGradientFill (ColourGradient (Colour (0xff17191b), 0.0f, 0.0f,
                                           Colour (0xff101214), 0.0f, (float) h, false));
        g.fillRect (0, 0, w, h);

        // Soft uneven patches.
        for (int i = 0; i < 160; ++i)
        {
            const float x = rng.nextFloat() * (float) w;
            const float y = rng.nextFloat() * (float) h;
            const float r = 18.0f + rng.nextFloat() * 70.0f;
            g.setColour ((rng.nextBool() ? Colour (0xff26292c) : Colour (0xff050607))
                          .withAlpha (0.035f + rng.nextFloat() * 0.04f));
            g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
        }

        // Wrinkle stipple.
        for (int i = 0; i < 26000; ++i)
        {
            const float x = rng.nextFloat() * (float) w;
            const float y = rng.nextFloat() * (float) h;
            const bool light = rng.nextFloat() < 0.56f;
            g.setColour ((light ? Colour (0xff9aa0a4) : Colour (0xff000000))
                          .withAlpha (0.025f + rng.nextFloat() * 0.065f));
            const float s = rng.nextFloat() < 0.3f ? 2.0f : 1.0f;
            g.fillRect (x, y, s, 1.0f);
        }

        // Subtle edge bevel.
        g.setGradientFill (ColourGradient (Colour (0x551e2124), 0.0f, 0.0f, Colour (0x00000000), 0.0f, 18.0f, false));
        g.fillRect (0, 0, w, 18);
        g.setGradientFill (ColourGradient (Colour (0x00000000), 0.0f, (float) h - 22.0f,
                                           Colour (0x77000000), 0.0f, (float) h, false));
        g.fillRect (0, h - 22, w, 22);
        g.setColour (Colour (0x33000000));
        g.drawRect (0, 0, w, h, 2);
        return img;
    }

    // Real Model D knob: black fluted skirt, recessed ring, spun-silver conical cap,
    // raised silver pointer fin, directional highlights and contact shadow.
    void paintKnobBody (Graphics& g, float cx, float cy, float r, float norm)
    {
        const float pi = MathConstants<float>::pi;
        const float angle = degreesToRadians (-135.0f + 270.0f * clampf (norm, 0.0f, 1.0f));

        // Contact shadow on the panel.
        g.setColour (Colour (0xaa000000));
        g.fillEllipse (cx - r * 1.06f + 2.0f, cy - r * 1.06f + 3.0f, r * 2.12f, r * 2.12f);

        // Outer bezel.
        g.setColour (Colour (0xff070809));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        // Fluted / knurled black skirt: radial wedges with directional light.
        const int teeth = 52;
        for (int i = 0; i < teeth; ++i)
        {
            const float a0 = -pi + (float) i * 2.0f * pi / (float) teeth;
            const float a1 = -pi + (float) (i + 1) * 2.0f * pi / (float) teeth;
            const float am = 0.5f * (a0 + a1);
            float b = 0.095f + 0.085f * jmax (0.0f, std::cos (am + 2.25f)) + 0.025f * std::cos (am * 2.0f);
            if (i % 2 != 0) b *= 0.72f;
            const float rr = r * (0.985f - 0.02f * (float) (i % 2));
            Path p;
            p.startNewSubPath (cx, cy);
            p.lineTo (cx + std::cos (a0) * rr, cy + std::sin (a0) * rr);
            p.lineTo (cx + std::cos (a1) * rr, cy + std::sin (a1) * rr);
            p.closeSubPath();
            g.setColour (Colour::fromFloatRGBA (b * 1.02f, b * 1.04f, b * 1.08f, 1.0f));
            g.fillPath (p);
        }

        // Outer rim and inner recess.
        g.setColour (Colour (0xff3e4246));
        g.drawEllipse (cx - r + 0.7f, cy - r + 0.7f, r * 2.0f - 1.4f, r * 2.0f - 1.4f, 1.1f);
        g.setColour (Colour (0xff0a0b0c));
        g.fillEllipse (cx - r * 0.79f, cy - r * 0.79f, r * 1.58f, r * 1.58f);
        g.setColour (Colour (0xff34373b));
        g.drawEllipse (cx - r * 0.79f, cy - r * 0.79f, r * 1.58f, r * 1.58f, 1.0f);

        // Dark chamfer just outside the silver cap.
        g.setColour (Colour (0xff030405));
        g.fillEllipse (cx - r * 0.68f, cy - r * 0.68f, r * 1.36f, r * 1.36f);

        // Spun silver cap: smooth diagonal metal gradient + lathe streaks + rim bevels.
        const float topR = r * 0.61f;
        g.setGradientFill (ColourGradient (Colour (0xfffcfbf5), cx - topR * 0.62f, cy - topR * 0.68f,
                                           Colour (0xffa3a7a9), cx + topR * 0.64f, cy + topR * 0.72f, false));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);

        // Fine lathe streaks.
        for (int i = 0; i < 20; ++i)
        {
            const float a = -pi + (float) i * 2.0f * pi / 20.0f;
            const float sx = std::cos (a), sy = std::sin (a);
            g.setColour ((i % 2 == 0 ? Colour (0x16ffffff) : Colour (0x18000000)));
            g.drawLine (cx + sx * topR * 0.32f, cy + sy * topR * 0.32f,
                        cx + sx * topR * 0.96f, cy + sy * topR * 0.96f, 0.9f);
        }

        // Soft specular wash across the upper-left quadrant.
        g.setGradientFill (ColourGradient (Colour (0x88fffdf6), cx - topR * 0.5f, cy - topR * 0.55f,
                                           Colour (0x00fffdf6), cx + topR * 0.08f, cy + topR * 0.12f, true));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);

        // Rim darkening toward lower-right.
        g.setGradientFill (ColourGradient (Colour (0x00000000), cx - topR * 0.05f, cy - topR * 0.05f,
                                           Colour (0x4c070708), cx + topR * 0.78f, cy + topR * 0.82f, true));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);

        // Rim of cap, with strong top-left bevel highlight and faint bounce below.
        g.setColour (Colour (0xff4f5458));
        g.drawEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f, 1.3f);
        Path arc;
        arc.addCentredArc (cx, cy, topR - 2.1f, topR - 2.1f, 0.0f,
                           degreesToRadians (-148.0f), degreesToRadians (-52.0f), true);
        g.setColour (Colour (0xbbffffff));
        g.strokePath (arc, PathStrokeType (1.25f));
        Path arc2;
        arc2.addCentredArc (cx, cy, topR - 2.2f, topR - 2.2f, 0.0f,
                            degreesToRadians (62.0f), degreesToRadians (118.0f), true);
        g.setColour (Colour (0x44fff8ea));
        g.strokePath (arc2, PathStrokeType (1.0f));

        // Machined center boss.
        g.setColour (Colour (0x55000000));
        g.fillEllipse (cx - topR * 0.17f + 0.6f, cy - topR * 0.17f + 0.8f, topR * 0.34f, topR * 0.34f);
        g.setColour (Colour (0xffdcdedc));
        g.fillEllipse (cx - topR * 0.14f, cy - topR * 0.14f, topR * 0.28f, topR * 0.28f);

        // Raised pointer fin, with a small contact shadow.
        const float px = std::sin (angle), py = -std::cos (angle);
        g.setColour (Colour (0x77000000));
        g.drawLine (cx + px * (r * 0.14f) + 1.3f, cy + py * (r * 0.14f) + 1.6f,
                    cx + px * (r * 0.96f) + 1.3f, cy + py * (r * 0.96f) + 1.6f,
                    jmax (3.0f, r * 0.11f));
        g.setColour (Colour (0xfff5f5f1));
        g.drawLine (cx + px * (r * 0.10f), cy + py * (r * 0.10f),
                    cx + px * (r * 0.93f), cy + py * (r * 0.93f),
                    jmax (2.4f, r * 0.085f));
        g.setColour (Colour (0x66a4a7aa));
        g.drawLine (cx + px * (r * 0.18f) + 1.0f, cy + py * (r * 0.18f) - 1.0f,
                    cx + px * (r * 0.86f) + 1.0f, cy + py * (r * 0.86f) - 1.0f, 0.8f);
    }

    void drawWaveIcon (Graphics& g, int wave, float cx, float cy, float size, bool active)
    {
        const float w = size, h = size * 0.72f;
        const float x0 = cx - w * 0.5f, x1 = cx + w * 0.5f;
        const float yb = cy + h * 0.5f, yt = cy - h * 0.5f;
        Path p;
        switch (wave)
        {
            case W_TRI:
                p.startNewSubPath (x0, yb); p.lineTo (cx, yt); p.lineTo (x1, yb);
                break;
            case W_SAW_TRI:
                p.startNewSubPath (x0, yb); p.lineTo (x0 + w * 0.32f, yt); p.lineTo (x0 + w * 0.32f, yb);
                p.lineTo (x0 + w * 0.72f, yt); p.lineTo (x1, yb);
                break;
            case W_SAW:
                p.startNewSubPath (x0, yb); p.lineTo (x0, yt); p.lineTo (x1, yb);
                break;
            case W_SQUARE:
                p.startNewSubPath (x0, yb); p.lineTo (x0, yt); p.lineTo (cx, yt);
                p.lineTo (cx, yb); p.lineTo (x1, yb);
                break;
            case W_WIDE:
                p.startNewSubPath (x0, yb); p.lineTo (x0, yt); p.lineTo (x0 + w * 0.68f, yt);
                p.lineTo (x0 + w * 0.68f, yb); p.lineTo (x1, yb);
                break;
            case W_NARROW:
            default:
                p.startNewSubPath (x0, yb); p.lineTo (x0, yt); p.lineTo (x0 + w * 0.32f, yt);
                p.lineTo (x0 + w * 0.32f, yb); p.lineTo (x1, yb);
                break;
        }
        g.setColour (active ? cSilk : cSilk.withMultipliedAlpha (0.86f));
        g.strokePath (p, PathStrokeType (size * 0.115f, PathStrokeType::mitered, PathStrokeType::rounded));
    }

    // Chunky rectangular rocker cap: two wedge facets, centre seam, bevels and a
    // soft contact shadow. Horizontal for ON/OFF, vertical for WHITE/PINK and OSC-3.
    void drawRocker (Graphics& g, Rectangle<float> b, RockerTone tone, bool vertical, bool on, bool topBrightWhenOff)
    {
        const RockerPalette pal = rockerPalette (tone);

        // Base and contact shadow.
        g.setColour (Colour (0x99000000));
        g.fillRoundedRectangle (b.translated (1.0f, 2.4f).reduced (0.5f), 3.2f);
        g.setColour (pal.deep);
        g.fillRoundedRectangle (b.reduced (1.0f), 3.0f);
        g.setColour (Colour (0xcc050607));
        g.drawRoundedRectangle (b.reduced (0.5f), 3.4f, 1.2f);

        const Rectangle<float> cap = b.reduced (2.6f, 2.0f);
        if (! vertical)
        {
            const float cx = cap.getCentreX();
            const bool leftBright = on;
            Path left, right;
            left.startNewSubPath (cap.getX(), cap.getY() + 1.5f);
            left.lineTo (cx, cap.getY() + 4.0f);
            left.lineTo (cx, cap.getBottom() - 4.0f);
            left.lineTo (cap.getX(), cap.getBottom() - 1.5f);
            left.closeSubPath();
            right.startNewSubPath (cx, cap.getY() + 4.0f);
            right.lineTo (cap.getRight(), cap.getY() + 1.5f);
            right.lineTo (cap.getRight(), cap.getBottom() - 1.5f);
            right.lineTo (cx, cap.getBottom() - 4.0f);
            right.closeSubPath();

            const Colour lCol = leftBright ? pal.lite : pal.mid;
            const Colour lCol2 = leftBright ? pal.mid : pal.dark;
            g.setGradientFill (ColourGradient (lCol, cap.getX(), cap.getY(), lCol2, cap.getX(), cap.getBottom(), false));
            g.fillPath (left);

            const Colour rCol = leftBright ? pal.dark : pal.lite;
            const Colour rCol2 = leftBright ? pal.deep : pal.mid;
            g.setGradientFill (ColourGradient (rCol, cx, cap.getY(), rCol2, cap.getRight(), cap.getBottom(), false));
            g.fillPath (right);

            g.setColour (pal.deep.withAlpha (0.85f));
            g.drawLine (cx, cap.getY() + 4.0f, cx, cap.getBottom() - 4.0f, 1.3f);
            g.setColour (Colour (0x66ffffff));
            if (leftBright) g.drawLine (cap.getX() + 2.0f, cap.getY() + 2.2f, cx - 1.0f, cap.getY() + 4.5f, 0.9f);
            else            g.drawLine (cx + 1.0f, cap.getY() + 4.5f, cap.getRight() - 2.0f, cap.getY() + 2.2f, 0.9f);
            g.setColour (Colour (0x77000000));
            g.drawLine (cap.getX() + 1.5f, cap.getBottom() - 1.0f, cx, cap.getBottom() - 3.5f, 0.9f);
            g.drawLine (cx, cap.getBottom() - 3.5f, cap.getRight() - 1.5f, cap.getBottom() - 1.0f, 0.9f);
        }
        else
        {
            const float cy = cap.getCentreY();
            const bool topBright = topBrightWhenOff ? ! on : on;
            Path top, bottom;
            top.startNewSubPath (cap.getX() + 1.5f, cap.getY());
            top.lineTo (cap.getRight() - 1.5f, cap.getY());
            top.lineTo (cap.getRight() - 4.0f, cy);
            top.lineTo (cap.getX() + 4.0f, cy);
            top.closeSubPath();
            bottom.startNewSubPath (cap.getX() + 4.0f, cy);
            bottom.lineTo (cap.getRight() - 4.0f, cy);
            bottom.lineTo (cap.getRight() - 1.5f, cap.getBottom());
            bottom.lineTo (cap.getX() + 1.5f, cap.getBottom());
            bottom.closeSubPath();

            const Colour t1 = topBright ? pal.lite : pal.mid;
            const Colour t2 = topBright ? pal.mid : pal.dark;
            g.setGradientFill (ColourGradient (t1, cap.getX(), cap.getY(), t2, cap.getRight(), cap.getY(), false));
            g.fillPath (top);

            const Colour b1 = topBright ? pal.dark : pal.lite;
            const Colour b2 = topBright ? pal.deep : pal.mid;
            g.setGradientFill (ColourGradient (b1, cap.getX(), cy, b2, cap.getRight(), cap.getBottom(), false));
            g.fillPath (bottom);

            g.setColour (pal.deep.withAlpha (0.85f));
            g.drawLine (cap.getX() + 4.0f, cy, cap.getRight() - 4.0f, cy, 1.3f);
            g.setColour (Colour (0x66ffffff));
            if (topBright) g.drawLine (cap.getX() + 2.2f, cap.getY() + 2.0f, cap.getX() + 3.0f, cy - 1.0f, 0.9f);
            else           g.drawLine (cap.getX() + 4.0f, cy + 1.0f, cap.getX() + 2.0f, cap.getBottom() - 2.0f, 0.9f);
            g.setColour (Colour (0x77000000));
            g.drawLine (cap.getRight() - 1.4f, cap.getY() + 1.5f, cap.getRight() - 3.6f, cy, 0.9f);
        }
    }

    // 1/4" phone jack: chrome ferrule, machined bevel, deep barrel, inner sleeve.
    void drawJack (Graphics& g, float cx, float cy, float r)
    {
        g.setColour (Colour (0x99000000));
        g.fillEllipse (cx - r - 2.0f, cy - r + 3.0f, r * 2.0f + 4.0f, r * 2.0f + 2.0f);

        g.setGradientFill (ColourGradient (Colour (0xffe4e6e4), cx - r * 0.55f, cy - r * 0.6f,
                                           Colour (0xff676c6e), cx + r * 0.55f, cy + r * 0.65f, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff232527));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.7f);

        g.setColour (Colour (0xff3e4244));
        g.drawEllipse (cx - r * 0.86f, cy - r * 0.86f, r * 1.72f, r * 1.72f, 1.2f);
        Path arc;
        arc.addCentredArc (cx, cy, r * 0.86f, r * 0.86f, 0.0f,
                           degreesToRadians (-148.0f), degreesToRadians (-62.0f), true);
        g.setColour (Colour (0xccffffff));
        g.strokePath (arc, PathStrokeType (1.1f));

        g.setColour (Colour (0xff0a0a0b));
        g.fillEllipse (cx - r * 0.69f, cy - r * 0.69f, r * 1.38f, r * 1.38f);
        g.setColour (Colour (0xff74797b));
        g.drawEllipse (cx - r * 0.69f, cy - r * 0.69f, r * 1.38f, r * 1.38f, 1.0f);

        g.setGradientFill (ColourGradient (Colour (0xff000000), cx - r * 0.2f, cy - r * 0.25f,
                                           Colour (0xff232526), cx + r * 0.25f, cy + r * 0.3f, true));
        g.fillEllipse (cx - r * 0.54f, cy - r * 0.54f, r * 1.08f, r * 1.08f);
        g.setColour (Colour (0xff3e4244));
        g.drawEllipse (cx - r * 0.31f, cy - r * 0.31f, r * 0.62f, r * 0.62f, 1.0f);
        g.setColour (Colour (0xff000000));
        g.fillEllipse (cx - r * 0.23f, cy - r * 0.23f, r * 0.46f, r * 0.46f);
        g.setColour (Colour (0x66aeb3b4));
        g.drawEllipse (cx - r * 0.54f, cy - r * 0.54f, r * 1.08f, r * 1.08f, 0.8f);
    }

    void drawScrew (Graphics& g, float cx, float cy, float r = 5.5f)
    {
        g.setColour (Colour (0x99000000));
        g.fillEllipse (cx - r - 1.0f, cy - r, r * 2.0f + 2.0f, r * 2.0f + 2.0f);
        g.setGradientFill (ColourGradient (Colour (0xff6b6e70), cx - r * 0.5f, cy - r * 0.5f,
                                           Colour (0xff161718), cx + r * 0.5f, cy + r * 0.5f, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff0d0e0f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
        g.setColour (Colour (0xff08090a));
        g.drawLine (cx - r * 0.52f, cy - r * 0.42f, cx + r * 0.52f, cy + r * 0.42f, 1.4f);
        g.drawLine (cx - r * 0.42f, cy + r * 0.52f, cx + r * 0.42f, cy - r * 0.52f, 1.4f);
    }

    void drawLed (Graphics& g, float cx, float cy, float r, bool on, Colour onColour, Colour offColour)
    {
        g.setColour (Colour (0x99000000));
        g.fillEllipse (cx - r - 2.0f, cy - r + 2.5f, r * 2.0f + 4.0f, r * 2.0f + 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xffc4c7c7), cx - r * 0.5f, cy - r * 0.5f,
                                           Colour (0xff424648), cx + r * 0.55f, cy + r * 0.55f, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff1c1e20));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
        g.setColour (Colour (0xff0a0b0c));
        g.fillEllipse (cx - r * 0.78f, cy - r * 0.78f, r * 1.56f, r * 1.56f);
        if (on)
        {
            g.setColour (onColour.withAlpha (0.28f));
            g.fillEllipse (cx - r * 1.25f, cy - r * 1.25f, r * 2.5f, r * 2.5f);
            g.setGradientFill (ColourGradient (Colour (0xffffb28c), cx - r * 0.22f, cy - r * 0.28f,
                                               onColour, cx + r * 0.45f, cy + r * 0.5f, true));
            g.fillEllipse (cx - r * 0.56f, cy - r * 0.56f, r * 1.12f, r * 1.12f);
            g.setColour (Colour (0xccfff1df));
            g.fillEllipse (cx - r * 0.28f, cy - r * 0.3f, r * 0.3f, r * 0.24f);
        }
        else
        {
            g.setGradientFill (ColourGradient (offColour.brighter (0.18f), cx - r * 0.25f, cy - r * 0.25f,
                                               offColour.darker (0.55f), cx + r * 0.35f, cy + r * 0.4f, true));
            g.fillEllipse (cx - r * 0.56f, cy - r * 0.56f, r * 1.12f, r * 1.12f);
            g.setColour (Colour (0x55ffffff));
            g.fillEllipse (cx - r * 0.27f, cy - r * 0.32f, r * 0.2f, r * 0.14f);
        }
    }
}

//==============================================================================
class ParamControl : public Component
{
public:
    ParamControl (MoogProcessor& p, const char* id)
        : proc (p), param (p.apvts.getParameter (id))
    {
        jassert (param != nullptr);
        setWantsKeyboardFocus (false);
        if (param != nullptr)
        {
            lastValue = param->convertFrom0to1 (param->getValue());
            initialised = true;
        }
    }

    void refresh()
    {
        if (param == nullptr) return;
        const float v = param->convertFrom0to1 (param->getValue());
        if (! initialised || std::fabs (v - lastValue) > 1.0e-5f)
        {
            initialised = true;
            lastValue = v;
            onValue (v);
            repaint();
        }
    }

protected:
    virtual void onValue (float) {}
    void editNorm (float n)
    {
        if (param == nullptr) return;
        param->setValueNotifyingHost (jlimit (0.0f, 1.0f, n));
        proc.setManual (true);
    }
    void setActual (float actual)
    {
        if (param == nullptr) return;
        editNorm (param->convertTo0to1 (actual));
    }

    MoogProcessor& proc;
    RangedAudioParameter* param;
    float lastValue = 0.0f;
    bool initialised = false;
};

//==============================================================================
class MoogKnob : public ParamControl
{
public:
    MoogKnob (MoogProcessor& p, const char* id, KnobKind k, float diameter,
              float lo, float hi, float stepV, StringArray tickLabels, int numIntervals)
        : ParamControl (p, id), kind (k), diam (diameter), minV (lo), maxV (hi), step (stepV),
          labels (std::move (tickLabels)), intervals (jmax (1, numIntervals))
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
        paramId = id != nullptr ? String (id) : String();
    }

    bool hitTest (int x, int y) override
    {
        const float rr = diam * 0.5f + 18.0f;
        return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= rr;
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const float cx = b.getCentreX();
        const float cy = b.getCentreY();
        const float r = diam * 0.5f;

        float norm = 0.0f;
        if (kind == KnobKind::RangeSel || kind == KnobKind::WaveSel)
            norm = jlimit (0.0f, 5.0f, lastValue) / 5.0f;
        else if (maxV > minV)
            norm = clampf ((lastValue - minV) / (maxV - minV), 0.0f, 1.0f);

        const float startDeg = -135.0f, sweepDeg = 270.0f;

        if (kind == KnobKind::RangeSel)
        {
            static const char* rangeNames[6] = { "LO", "32'", "16'", "8'", "4'", "2'" };
            const int sel = jlimit (0, 5, (int) std::lround (lastValue));
            const float labelR = r + 21.0f;
            for (int i = 0; i < 6; ++i)
            {
                const float ang = degreesToRadians (startDeg + sweepDeg * (float) i / 5.0f);
                const float sx = std::sin (ang), cyv = -std::cos (ang);
                g.setColour (cSilk.withMultipliedAlpha (i == sel ? 1.0f : 0.82f));
                g.drawLine (cx + sx * (r + 4.0f), cy + cyv * (r + 4.0f),
                            cx + sx * (r + 10.0f), cy + cyv * (r + 10.0f), i == sel ? 1.8f : 1.2f);
                const float lx = cx + sx * labelR, ly = cy + cyv * labelR;
                silkText (g, rangeNames[i], lx - 19.0f, ly - 8.5f, 38.0f, 17.0f,
                          i == sel ? 13.5f : 12.6f, true, Justification::centred, false, i == sel ? 1.0f : 0.86f);
            }
        }
        else if (kind == KnobKind::WaveSel)
        {
            const int sel = jlimit (0, 5, (int) std::lround (lastValue));
            const float iconR = r + 18.0f;
            for (int i = 0; i < 6; ++i)
            {
                const float ang = degreesToRadians (startDeg + sweepDeg * (float) i / 5.0f);
                const float sx = std::sin (ang), cyv = -std::cos (ang);
                g.setColour (cSilk.withMultipliedAlpha (i == sel ? 1.0f : 0.78f));
                g.drawLine (cx + sx * (r + 3.5f), cy + cyv * (r + 3.5f),
                            cx + sx * (r + 7.5f), cy + cyv * (r + 7.5f), i == sel ? 1.6f : 1.0f);
                drawWaveIcon (g, i, cx + sx * iconR, cy + cyv * iconR, 17.0f, i == sel);
            }
        }
        else
        {
            const float labelR = (kind == KnobKind::Frequency || diam <= 50.1f) ? r + 16.0f : r + 21.0f;
            for (int i = 0; i <= intervals; ++i)
            {
                const float ang = degreesToRadians (startDeg + sweepDeg * (float) i / (float) intervals);
                const float sx = std::sin (ang), cyv = -std::cos (ang);
                const bool major = (i % 2 == 0);
                g.setColour (Colour (0xffd7d3c7).withAlpha (major ? 0.9f : 0.66f));
                g.drawLine (cx + sx * (r + 4.2f), cy + cyv * (r + 4.2f),
                            cx + sx * (r + (major ? 9.2f : 7.0f)), cy + cyv * (r + (major ? 9.2f : 7.0f)),
                            major ? 1.35f : 1.0f);
                if (i < labels.size() && labels[i].isNotEmpty())
                {
                    const float fs = jlimit (10.2f, 13.2f, diam * 0.225f);
                    const float lx = cx + sx * labelR, ly = cy + cyv * labelR;
                    silkText (g, labels[i], lx - 19.0f, ly - 7.5f, 38.0f, 15.0f, fs, true,
                              Justification::centred, false, 0.88f);
                }
            }
        }

        paintKnobBody (g, cx, cy, r, norm);
    }

    void mouseDown (const MouseEvent& e) override
    {
        if (param == nullptr) return;
        dragging = false;
        dragStartY = e.position.y;
        startNorm = param->getValue();
        startActual = lastValue;
        param->beginChangeGesture();
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (param == nullptr) return;
        const float dy = dragStartY - e.position.y;
        if (kind == KnobKind::RangeSel || kind == KnobKind::WaveSel)
        {
            if (! dragging && std::fabs (dy) < 4.0f) return;
            dragging = true;
            const int idx = jlimit (0, 5, (int) std::lround (startActual + dy / 32.0f));
            setActual ((float) idx);
        }
        else
        {
            if (! dragging && std::fabs (dy) < 2.0f) return;
            dragging = true;
            float n = startNorm + dy / 175.0f;
            if (step > 0.0f)
            {
                const float v = minV + jlimit (0.0f, 1.0f, n) * (maxV - minV);
                const float snapped = minV + std::round ((v - minV) / step) * step;
                n = param->convertTo0to1 (jlimit (minV, maxV, snapped));
            }
            editNorm (n);
            if (paramId == ids::glideTime && dy > 2.0f)
                if (auto* g = proc.apvts.getParameter (ids::glideOn))
                    if (g->getValue() < 0.5f) g->setValueNotifyingHost (1.0f);
        }
    }

    void mouseUp (const MouseEvent&) override
    {
        if (param == nullptr) return;
        if (! dragging && (kind == KnobKind::RangeSel || kind == KnobKind::WaveSel))
            setActual ((float) (((int) std::lround (startActual) + 1) % 6));
        param->endChangeGesture();
        dragging = false;
    }

    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        if (param == nullptr || std::fabs (w.deltaY) < 0.001f) return;
        if (kind == KnobKind::RangeSel || kind == KnobKind::WaveSel)
        {
            const int dir = w.deltaY > 0.0f ? 1 : -1;
            setActual ((float) ((((int) std::lround (lastValue) + dir) % 6 + 6) % 6));
        }
        else
        {
            float n = param->getValue() + (w.deltaY > 0.0f ? 0.025f : -0.025f);
            if (step > 0.0f)
            {
                const float v = minV + jlimit (0.0f, 1.0f, n) * (maxV - minV);
                const float snapped = minV + std::round ((v - minV) / step) * step;
                n = param->convertTo0to1 (jlimit (minV, maxV, snapped));
            }
            editNorm (n);
        }
    }

    void mouseDoubleClick (const MouseEvent&) override
    {
        if (param == nullptr) return;
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getDefaultValue());
        param->endChangeGesture();
        proc.setManual (true);
    }

private:
    KnobKind kind;
    float diam = 50.0f, minV = 0.0f, maxV = 1.0f, step = 0.0f;
    StringArray labels;
    int intervals = 10;
    String paramId;
    bool dragging = false;
    float dragStartY = 0.0f, startNorm = 0.0f, startActual = 0.0f;
};

//==============================================================================
class RockerSwitch : public ParamControl
{
public:
    RockerSwitch (MoogProcessor& p, const char* id, RockerTone t, bool vert = false, bool topOff = false)
        : ParamControl (p, id), tone (t), vertical (vert), topBrightWhenOff (topOff)
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    void paint (Graphics& g) override
    {
        drawRocker (g, getLocalBounds().toFloat().reduced (1.0f), tone, vertical, lastValue > 0.5f, topBrightWhenOff);
    }

    void mouseDown (const MouseEvent&) override
    {
        if (param == nullptr) return;
        const bool wasOn = param->getValue() > 0.5f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (wasOn ? 0.0f : 1.0f);
        param->endChangeGesture();
        proc.setManual (true);
        lastValue = wasOn ? 0.0f : 1.0f;
        repaint();
    }

private:
    RockerTone tone;
    bool vertical = false;
    bool topBrightWhenOff = false;
};

class MomentaryRocker : public Component
{
public:
    explicit MomentaryRocker (std::function<void()> cb, RockerTone t = RockerTone::Blue)
        : onClick (std::move (cb)), tone (t)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    void paint (Graphics& g) override
    {
        drawRocker (g, getLocalBounds().toFloat().reduced (1.0f), tone, false, true, false);
    }
    void mouseDown (const MouseEvent&) override { if (onClick) onClick(); }

private:
    std::function<void()> onClick;
    RockerTone tone;
};

//==============================================================================
class TopButton : public Button
{
public:
    explicit TopButton (const String& t, float fs = 12.0f) : Button (t), fontSz (fs)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    void setActive (bool a)
    {
        if (active != a) { active = a; repaint(); }
    }

    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        Colour bg = active ? Colour (0xff3b3d3f) : Colour (0xff1c1e21);
        if (down) bg = bg.darker (0.25f);
        else if (over) bg = bg.brighter (0.14f);
        g.setColour (bg);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (active ? Colour (0xff9b9890) : Colour (0xff3f4347));
        g.drawRoundedRectangle (r, 2.0f, 1.0f);
        g.setFont (uiFont (fontSz, true));
        g.setColour (active ? cSilk : cSilkDim);
        g.drawText (getButtonText(), r, Justification::centred, false);
    }

private:
    bool active = false;
    float fontSz = 12.0f;
};

class PatchScreen : public Component
{
public:
    explicit PatchScreen (MoogProcessor& p) : proc (p)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (Colour (0xff0c0d0f));
        g.fillRoundedRectangle (b, 2.0f);
        g.setColour (Colour (0xff44484d));
        g.drawRoundedRectangle (b.reduced (0.5f), 2.0f, 1.0f);

        const int idx = jlimit (0, 31, proc.getCurrentPatchIndex());
        const String label = String::charToString ((juce_wchar) ('A' + idx / 8)) + String (idx % 8 + 1);
        silkText (g, label, b.getX() + 10.0f, b.getY(), 40.0f, b.getHeight(), 14.5f, true, Justification::centredLeft);
        silkText (g, proc.getPatchName (idx), b.getX() + 50.0f, b.getY(), b.getWidth() - 150.0f, b.getHeight(),
                  14.5f, true, Justification::centredLeft);
        const String state = proc.isManual() ? "MANUAL" : (proc.isPatchUser (idx) ? "USER" : "FACTORY");
        silkText (g, state, b.getRight() - 104.0f, b.getY(), 90.0f, b.getHeight(), 10.0f, true,
                  Justification::centredRight, false, 0.72f);
        g.setColour (cSilkDim);
        Path p;
        const float cx = b.getRight() - 14.0f, cy = b.getCentreY();
        p.startNewSubPath (cx - 3.5f, cy - 1.8f);
        p.lineTo (cx, cy + 2.2f);
        p.lineTo (cx + 3.5f, cy - 1.8f);
        g.strokePath (p, PathStrokeType (1.4f));
    }

    void mouseDown (const MouseEvent&) override
    {
        PopupMenu menu;
        for (int i = 0; i < 32; ++i)
        {
            const String lab = String::charToString ((juce_wchar) ('A' + i / 8)) + String (i % 8 + 1)
                             + "   " + proc.getPatchName (i);
            menu.addItem (i + 1, lab, proc.getCurrentPatchIndex() == i);
        }
        menu.showMenuAsync (PopupMenu::Options().withTargetComponent (this),
                            [this] (int r)
                            {
                                if (r > 0)
                                {
                                    proc.loadPatch (r - 1);
                                    repaint();
                                    if (onPatchChanged) onPatchChanged();
                                }
                            });
    }

    std::function<void()> onPatchChanged;
    MoogProcessor& proc;
};

//==============================================================================
// Ribbed cream thermo-plastic wheel in a deep recess, mounted in the left cheek.
class WheelControl : public Component
{
public:
    WheelControl (MoogProcessor& p, bool pitchWheel) : proc (p), isPitch (pitchWheel)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const float cx = b.getCentreX();
        const float labelH = 20.0f;
        const Rectangle<float> slot (cx - 16.0f, 3.0f, 32.0f, b.getHeight() - labelH - 7.0f);

        // Recessed well.
        g.setColour (Colour (0xcc000000));
        g.fillRoundedRectangle (slot.expanded (4.0f, 2.0f), 6.0f);
        g.setColour (Colour (0xff20150e));
        g.drawRoundedRectangle (slot.expanded (4.0f, 2.0f).reduced (0.5f), 6.0f, 1.2f);
        g.setGradientFill (ColourGradient (Colour (0xff2c2017), slot.getX(), slot.getY(),
                                           Colour (0xff090807), slot.getX(), slot.getBottom(), false));
        g.fillRoundedRectangle (slot, 5.0f);

        const float v = isPitch ? proc.uiPitchBend() : proc.uiModWheel();
        const float norm = isPitch ? clampf ((v + 1.0f) * 0.5f, 0.0f, 1.0f) : clampf (v, 0.0f, 1.0f);

        // Ribbed ivory wheel body.
        Rectangle<float> wheel (cx - 13.0f, slot.getY() + 5.0f, 26.0f, slot.getHeight() - 10.0f);
        g.setColour (Colour (0xaa000000));
        g.fillRoundedRectangle (wheel.translated (1.5f, 2.0f).expanded (1.0f), 12.0f);
        g.setGradientFill (ColourGradient (Colour (0xff958b73), wheel.getX(), wheel.getCentreY(),
                                           Colour (0xfff0e6cd), wheel.getCentreX(), wheel.getCentreY(), false));
        g.fillRoundedRectangle (wheel, 11.0f);
        g.setGradientFill (ColourGradient (Colour (0x00ffffff), wheel.getCentreX(), wheel.getY(),
                                           Colour (0x66b4a88c), wheel.getRight(), wheel.getY(), false));
        g.fillRoundedRectangle (wheel, 11.0f);

        // Horizontal ribs and shading.
        for (float y = wheel.getY() + 5.0f; y < wheel.getBottom() - 3.0f; y += 3.2f)
        {
            g.setColour (Colour (0x42000000));
            g.drawLine (wheel.getX() + 5.0f, y, wheel.getRight() - 5.0f, y, 0.8f);
            g.setColour (Colour (0x38fff9e8));
            g.drawLine (wheel.getX() + 5.0f, y + 1.1f, wheel.getRight() - 5.0f, y + 1.1f, 0.7f);
        }
        g.setColour (Colour (0x993b2f21));
        g.drawRoundedRectangle (wheel, 11.0f, 1.1f);
        g.setColour (Colour (0x55ffffff));
        g.drawLine (wheel.getX() + 5.0f, wheel.getY() + 8.0f, wheel.getX() + 5.0f, wheel.getBottom() - 10.0f, 1.0f);

        // Position notch across the wheel.
        const float travel = wheel.getHeight() - 22.0f;
        const float my = wheel.getY() + 11.0f + (1.0f - norm) * travel;
        g.setColour (Colour (0xbb3d3323));
        g.fillRoundedRectangle (wheel.getX() + 3.0f, my - 2.0f, wheel.getWidth() - 6.0f, 4.0f, 2.0f);
        g.setColour (Colour (0x99fbf5e6));
        g.fillRoundedRectangle (wheel.getX() + 4.0f, my - 1.2f, wheel.getWidth() - 8.0f, 1.5f, 1.0f);

        silkText (g, isPitch ? "PITCH" : "MOD", b.getX(), b.getBottom() - labelH, b.getWidth(), labelH,
                  9.2f, true, Justification::centred, false, 0.85f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        dragging = true;
        dragStartY = e.position.y;
        startValue = isPitch ? proc.uiPitchBend() : proc.uiModWheel();
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return;
        const float dy = dragStartY - e.position.y;
        if (isPitch)
            proc.uiSetPitchBend (clampf (startValue + dy / 70.0f, -1.0f, 1.0f));
        else
            proc.uiSetModWheel (clampf (startValue + dy / 95.0f, 0.0f, 1.0f));
        repaint();
    }

    void mouseUp (const MouseEvent&) override
    {
        dragging = false;
        if (isPitch) proc.uiSetPitchBend (0.0f);
        repaint();
    }

    void mouseDoubleClick (const MouseEvent&) override
    {
        if (isPitch) proc.uiSetPitchBend (0.0f);
        else proc.uiSetModWheel (0.0f);
        repaint();
    }

private:
    MoogProcessor& proc;
    bool isPitch = true;
    bool dragging = false;
    float dragStartY = 0.0f, startValue = 0.0f;
};

//==============================================================================
// 44-key F-to-C keybed: warm ivory whites, glossy tapered blacks, no printed notes.
class Keyboard : public Component
{
public:
    explicit Keyboard (MoogProcessor& p) : proc (p)
    {
        setWantsKeyboardFocus (false);
        setMouseCursor (MouseCursor::PointingHandCursor);
        buildKeys();
    }

    void resized() override { buildKeys(); }

    void paint (Graphics& g) override
    {
        const float mod = proc.uiModMeter();
        const float baseHue = 0.078f + 0.055f * mod;

        // Dark key slip behind everything.
        g.setColour (Colour (0xff0b0a09));
        g.fillRect (getLocalBounds());

        // White keys.
        for (const auto& k : keys)
        {
            if (k.black) continue;
            Rectangle<float> r = k.r;
            const float env = proc.uiKeyEnv (k.note);

            // Cast shadow on the slip and between keys.
            g.setColour (Colour (0xaa000000));
            g.fillRect (r.getX() + 1.0f, r.getY(), 2.0f, r.getHeight());

            const bool active = env > 0.001f;
            Colour topCol = cKeyIvoryLo, botCol = cKeyIvory;
            if (active)
            {
                const Colour glow = Colour::fromHSV (jlimit (0.02f, 0.16f, baseHue), 0.52f, 0.80f + 0.18f * env, 1.0f);
                topCol = cKeyIvoryLo.interpolatedWith (glow.darker (0.08f), clampf (env, 0.0f, 1.0f));
                botCol = cKeyIvory.interpolatedWith (glow, clampf (env, 0.0f, 1.0f));
            }

            const Rectangle<float> keyFace (r.getX() + 1.1f, r.getY(), r.getWidth() - 1.6f, r.getHeight() - 2.0f);
            g.setGradientFill (ColourGradient (topCol, keyFace.getX(), keyFace.getY(),
                                               botCol, keyFace.getX(), keyFace.getBottom(), false));
            Path kp;
            kp.addRoundedRectangle (keyFace, 2.4f);
            g.fillPath (kp);

            // Warm side shading and front lip.
            g.setGradientFill (ColourGradient (Colour (0x24000000), keyFace.getX(), 0.0f,
                                               Colour (0x00000000), keyFace.getX() + 8.0f, 0.0f, false));
            g.fillRect (keyFace.getX(), keyFace.getY(), 8.0f, keyFace.getHeight());
            g.setGradientFill (ColourGradient (Colour (0x00000000), keyFace.getX(), keyFace.getBottom() - 22.0f,
                                               Colour (0x401a1208), keyFace.getX(), keyFace.getBottom(), false));
            g.fillRect (keyFace.getX(), keyFace.getBottom() - 22.0f, keyFace.getWidth(), 22.0f);

            g.setColour (Colour (0xff41382b));
            g.drawRoundedRectangle (keyFace, 2.4f, 1.0f);
            g.setColour (Colour (0x55fff9e8));
            g.drawLine (keyFace.getX() + 2.0f, keyFace.getY() + 1.0f,
                        keyFace.getX() + 2.0f, keyFace.getBottom() - 5.0f, 0.9f);
        }

        // Black keys: cast shadow + tapered glossy body.
        for (const auto& k : keys)
        {
            if (! k.black) continue;
            Rectangle<float> r = k.r;
            const float env = proc.uiKeyEnv (k.note);
            const bool active = env > 0.001f;

            Path body;
            const float inset = 1.2f;
            const float topInset = 2.8f;   // tapers slightly toward the fallboard
            const float x0 = r.getX() + inset, x1 = r.getRight() - inset;
            const float y0 = r.getY() - 2.0f, y1 = r.getBottom();
            const float bt = 3.2f;
            body.startNewSubPath (x0 + topInset, y0);
            body.lineTo (x1 - topInset, y0);
            body.lineTo (x1 - 1.0f, y1 - bt);
            body.quadraticTo (x1 - 1.0f, y1, x1 - bt, y1);
            body.lineTo (x0 + bt, y1);
            body.quadraticTo (x0 + 1.0f, y1, x0 + 1.0f, y1 - bt);
            body.closeSubPath();

            // Shadow onto white keys.
            g.setColour (Colour (0x66000000));
            g.fillRoundedRectangle (r.translated (2.4f, 2.6f).reduced (0.6f), 3.0f);

            Colour topCol = Colour (0xff1c1d1f), botCol = Colour (0xff090a0b);
            if (active)
            {
                const Colour glow = Colour::fromHSV (jlimit (0.02f, 0.16f, baseHue), 0.74f, 0.34f + 0.34f * env, 1.0f);
                topCol = topCol.interpolatedWith (glow, env);
                botCol = botCol.interpolatedWith (glow.darker (0.25f), env);
            }
            g.setGradientFill (ColourGradient (topCol, r.getX(), y0, botCol, r.getX(), y1, false));
            g.fillPath (body);

            // Glossy top bevel and front face.
            g.setColour (active ? Colour (0x88e9b781) : Colour (0x664a4e53));
            g.drawLine (x0 + topInset + 1.0f, y0 + 2.0f, x1 - topInset - 1.0f, y0 + 2.0f, 1.1f);
            g.setColour (Colour (0x992b2d30));
            g.drawLine (x0 + 2.2f, y1 - 4.2f, x1 - 2.2f, y1 - 4.2f, 1.1f);
            g.setColour (Colour (0xff313438));
            g.strokePath (body, PathStrokeType (1.0f));
        }
    }

    void mouseDown (const MouseEvent& e) override
    {
        mouseNote = noteAt (e.position);
        if (mouseNote >= 0) proc.uiNoteOn (mouseNote);
    }

    void mouseDrag (const MouseEvent& e) override
    {
        const int n = noteAt (e.position);
        if (n != mouseNote)
        {
            if (mouseNote >= 0) proc.uiNoteOff (mouseNote);
            mouseNote = n;
            if (mouseNote >= 0) proc.uiNoteOn (mouseNote);
        }
    }

    void mouseUp (const MouseEvent&) override
    {
        if (mouseNote >= 0) proc.uiNoteOff (mouseNote);
        mouseNote = -1;
    }

private:
    struct KeyRect { int note; Rectangle<float> r; bool black; };

    void buildKeys()
    {
        keys.clear();
        const float w = (float) jmax (1, getWidth());
        const float h = (float) jmax (1, getHeight());
        const int whiteCount = 26;
        const float ww = w / (float) whiteCount;
        const float bw = ww * 0.60f;
        const float bh = h * 0.635f;
        int wi = 0;
        for (int note = 29; note <= 72; ++note)
        {
            const int pc = note % 12;
            const bool black = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
            if (! black)
            {
                keys.push_back ({ note, Rectangle<float> ((float) wi * ww, 0.0f, ww, h), false });
                ++wi;
            }
            else
            {
                float x = (float) wi * ww - bw * 0.5f;
                if (x < 0.0f) x = 0.0f;
                keys.push_back ({ note, Rectangle<float> (x, 0.0f, bw, bh), true });
            }
        }
    }

    int noteAt (Point<float> pt) const
    {
        for (const auto& k : keys)
            if (k.black && k.r.contains (pt)) return k.note;
        for (const auto& k : keys)
            if (! k.black && k.r.contains (pt)) return k.note;
        return -1;
    }

    MoogProcessor& proc;
    std::vector<KeyRect> keys;
    int mouseNote = -1;
};

//==============================================================================
// Small controls inside the EXT drawer (plugin-only parameters kept off the
// hardware panel): silver knob, cycle box, and compact rocker.
class MiniKnob : public ParamControl
{
public:
    MiniKnob (MoogProcessor& p, const char* id, String cap, float lo, float hi, float stepV,
              std::function<String (float)> formatter)
        : ParamControl (p, id), caption (std::move (cap)), minV (lo), maxV (hi), step (stepV), fmt (std::move (formatter))
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        silkText (g, caption, b.getX(), 0.0f, b.getWidth(), 22.0f, 12.0f, true, Justification::centred, false, 0.92f);
        const float cx = b.getCentreX(), cy = 60.0f, r = 20.0f;
        const float norm = maxV > minV ? clampf ((lastValue - minV) / (maxV - minV), 0.0f, 1.0f) : 0.0f;
        g.setColour (Colour (0xffcfcbc0).withAlpha (0.75f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = degreesToRadians (-135.0f + 270.0f * (float) i / 10.0f);
            g.drawLine (cx + std::sin (a) * (r + 3.5f), cy - std::cos (a) * (r + 3.5f),
                        cx + std::sin (a) * (r + (i % 5 == 0 ? 8.0f : 6.0f)),
                        cy - std::cos (a) * (r + (i % 5 == 0 ? 8.0f : 6.0f)), 1.0f);
        }
        paintKnobBody (g, cx, cy, r, norm);
        silkText (g, fmt ? fmt (lastValue) : String (lastValue, 2), b.getX(), 94.0f, b.getWidth(), 24.0f,
                  13.0f, true, Justification::centred, false, 0.92f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        if (param == nullptr) return;
        dragY = e.position.y;
        startNorm = param->getValue();
        param->beginChangeGesture();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (param == nullptr) return;
        float n = startNorm + (dragY - e.position.y) / 150.0f;
        if (step > 0.0f)
        {
            const float v = minV + jlimit (0.0f, 1.0f, n) * (maxV - minV);
            n = param->convertTo0to1 (jlimit (minV, maxV, minV + std::round ((v - minV) / step) * step));
        }
        editNorm (n);
    }
    void mouseUp (const MouseEvent&) override
    {
        if (param != nullptr) param->endChangeGesture();
    }
    void mouseDoubleClick (const MouseEvent&) override
    {
        if (param == nullptr) return;
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getDefaultValue());
        param->endChangeGesture();
        proc.setManual (true);
    }

private:
    String caption;
    float minV, maxV, step;
    std::function<String (float)> fmt;
    float dragY = 0.0f, startNorm = 0.0f;
};

class MiniCycle : public ParamControl
{
public:
    MiniCycle (MoogProcessor& p, const char* id, String cap, StringArray labs)
        : ParamControl (p, id), caption (std::move (cap)), labels (std::move (labs))
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        silkText (g, caption, b.getX(), 0.0f, b.getWidth(), 22.0f, 12.0f, true, Justification::centred, false, 0.92f);
        const Rectangle<float> box (b.getCentreX() - 62.0f, 42.0f, 124.0f, 42.0f);
        g.setColour (Colour (0xaa000000));
        g.fillRoundedRectangle (box.translated (1.0f, 2.0f), 3.0f);
        g.setColour (Colour (0xff24272a));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (Colour (0xff5b6065));
        g.drawRoundedRectangle (box.reduced (0.5f), 3.0f, 1.2f);
        const int idx = jlimit (0, labels.size() - 1, (int) std::lround (lastValue));
        silkText (g, labels[idx], box.getX() + 10.0f, box.getY(), box.getWidth() - 20.0f, box.getHeight(),
                  14.0f, true, Justification::centred, false, 0.96f);
        silkText (g, "CLICK TO CYCLE", b.getX(), 94.0f, b.getWidth(), 20.0f, 8.8f, true,
                  Justification::centred, false, 0.55f);
    }
    void mouseDown (const MouseEvent&) override
    {
        if (param == nullptr || labels.isEmpty()) return;
        int idx = jlimit (0, labels.size() - 1, (int) std::lround (lastValue));
        idx = (idx + 1) % labels.size();
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) idx));
        param->endChangeGesture();
        proc.setManual (true);
        lastValue = (float) idx;
        repaint();
    }
private:
    String caption;
    StringArray labels;
};

class MiniToggle : public ParamControl
{
public:
    MiniToggle (MoogProcessor& p, const char* id, String cap, RockerTone t, String offText, String onText)
        : ParamControl (p, id), caption (std::move (cap)), tone (t), offLabel (std::move (offText)), onLabel (std::move (onText))
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }
    void paint (Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        silkText (g, caption, b.getX(), 0.0f, b.getWidth(), 22.0f, 12.0f, true, Justification::centred, false, 0.92f);
        const Rectangle<float> r (b.getCentreX() - 24.0f, 42.0f, 48.0f, 26.0f);
        drawRocker (g, r.reduced (1.0f), tone, false, lastValue > 0.5f, false);
        silkText (g, lastValue > 0.5f ? onLabel : offLabel, b.getX(), 78.0f, b.getWidth(), 22.0f,
                  12.0f, true, Justification::centred, false, 0.9f);
    }
    void mouseDown (const MouseEvent&) override
    {
        if (param == nullptr) return;
        const bool on = param->getValue() > 0.5f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (on ? 0.0f : 1.0f);
        param->endChangeGesture();
        proc.setManual (true);
        lastValue = on ? 0.0f : 1.0f;
        repaint();
    }
private:
    String caption, offLabel, onLabel;
    RockerTone tone;
};

//==============================================================================
struct MoogEditor::Impl
{
    MoogEditor& ed;
    MoogProcessor& proc;

    std::vector<std::unique_ptr<Component>> owned;
    std::vector<ParamControl*> controls;
    std::vector<Component*> extControls;
    PatchScreen* patchScreen = nullptr;
    TopButton* manualBtn = nullptr;
    TopButton* extBtn = nullptr;
    WheelControl* pitchWheel = nullptr;
    WheelControl* modWheel = nullptr;
    Keyboard keyboard;

    Image woodTex, panelTex;
    bool extOpen = false;
    bool lastPower = true;
    bool lastOverload = false;

    Impl (MoogEditor& e, MoogProcessor& p) : ed (e), proc (p), keyboard (p)
    {
        build();
    }

    template <typename T>
    T* own (std::unique_ptr<T> ptr, int x, int y, int w, int h)
    {
        T* raw = ptr.get();
        raw->setBounds (x, y, w, h);
        ed.addAndMakeVisible (*raw);
        owned.push_back (std::move (ptr));
        return raw;
    }

    MoogKnob* knob (const char* id, KnobKind kind, float diam, float lo, float hi, float step,
                    StringArray labels, int intervals, float cx, float cy)
    {
        auto k = std::make_unique<MoogKnob> (proc, id, kind, diam, lo, hi, step, std::move (labels), intervals);
        const int half = (int) std::ceil (diam * 0.5f + 38.0f);
        MoogKnob* raw = own (std::move (k), (int) std::lround (cx) - half, (int) std::lround (cy) - half,
                             half * 2, half * 2);
        controls.push_back (raw);
        return raw;
    }

    RockerSwitch* rocker (const char* id, RockerTone tone, bool vertical, bool topOff, float cx, float cy,
                          int w, int h)
    {
        auto r = std::make_unique<RockerSwitch> (proc, id, tone, vertical, topOff);
        RockerSwitch* raw = own (std::move (r), (int) std::lround (cx) - w / 2, (int) std::lround (cy) - h / 2, w, h);
        controls.push_back (raw);
        return raw;
    }

    TopButton* topButton (const String& text, float fs, int x, int y, int w, int h,
                          std::function<void()> onClick)
    {
        auto b = std::make_unique<TopButton> (text, fs);
        TopButton* raw = own (std::move (b), x, y, w, h);
        raw->onClick = std::move (onClick);
        return raw;
    }

    void refreshControls()
    {
        for (auto* c : controls) c->refresh();
        if (patchScreen) patchScreen->repaint();
        if (manualBtn) manualBtn->setActive (proc.isManual());
        ed.repaint();
    }

    void stepPatch (int delta)
    {
        int idx = proc.getCurrentPatchIndex() + delta;
        idx = ((idx % 32) + 32) % 32;
        proc.loadPatch (idx);
        refreshControls();
    }

    void setExtOpen (bool open)
    {
        extOpen = open;
        for (auto* c : extControls) c->setVisible (open);
        keyboard.setVisible (! open);
        if (pitchWheel) pitchWheel->setVisible (! open);
        if (modWheel) modWheel->setVisible (! open);
        if (extBtn) extBtn->setActive (open);
        ed.repaint();
    }

    void build()
    {
        woodTex = makeWoodTexture ((int) kW, (int) kH);
        panelTex = makePanelTexture ((int) kPanelW, (int) kPanelH);

        StringArray empty;
        const StringArray zeroTen { "0", "", "2", "", "4", "", "6", "", "8", "", "10" };
        const StringArray timeLbl { "10", "", "200", "", "600", "", "1", "", "5", "", "10" };
        const StringArray tuneLbl { "-2", "-1", "0", "1", "2" };
        const StringArray cutoffLbl { "-4", "", "-2", "", "0", "", "2", "", "4" };
        const StringArray freqLbl { "-7", "", "-5", "", "-3", "", "-1", "", "1", "", "3", "", "5", "", "7" };

        // ---------- Top utility strip (preset strip + EXT drawer) ----------
        topButton ("<", 13.0f, 16, 4, 26, 28, [this] { stepPatch (-1); });
        auto ps = std::make_unique<PatchScreen> (proc);
        patchScreen = own (std::move (ps), 44, 4, 344, 28);
        patchScreen->onPatchChanged = [this] { refreshControls(); };
        topButton (">", 13.0f, 390, 4, 26, 28, [this] { stepPatch (1); });
        manualBtn = topButton ("MANUAL", 11.0f, 424, 4, 76, 28, [this]
        {
            proc.setManual (true);
            refreshControls();
        });
        topButton ("WRITE", 11.0f, 504, 4, 60, 28, [this]
        {
            proc.writePatch();
            refreshControls();
        });
        extBtn = topButton ("EXT", 11.0f, 1698, 4, 62, 28, [this] { setExtOpen (! extOpen); });

        // ---------- CONTROLLERS ----------
        knob (ids::masterTune, KnobKind::Continuous, 54.0f, -50.0f, 50.0f, 0.0f, tuneLbl, 4, 120.0f, 178.0f);
        rocker (ids::oscModOn, RockerTone::Orange, false, false, 225.0f, 170.0f, 46, 26);
        knob (ids::glideTime, KnobKind::Continuous, 50.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, 64.0f, 356.0f);
        knob (ids::modMix, KnobKind::Continuous, 50.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, 200.0f, 356.0f);

        // ---------- OSCILLATOR BANK ----------
        const float rangeX = 372.0f, freqX = 516.0f, waveX = 650.0f;
        const float rowY[3] = { 148.0f, 274.0f, 398.0f };
        const char* rangeIds[3] = { ids::osc1Range, ids::osc2Range, ids::osc3Range };
        const char* waveIds[3]  = { ids::osc1Wave, ids::osc2Wave, ids::osc3Wave };
        for (int i = 0; i < 3; ++i)
        {
            knob (rangeIds[i], KnobKind::RangeSel, 64.0f, 0.0f, 5.0f, 1.0f, empty, 5, rangeX, rowY[i]);
            knob (waveIds[i], KnobKind::WaveSel, 56.0f, 0.0f, 5.0f, 1.0f, empty, 5, waveX, rowY[i] + (i == 0 ? 2.0f : 6.0f));
        }
        knob (ids::osc2Coarse, KnobKind::Frequency, 60.0f, -7.0f, 7.0f, 1.0f, freqLbl, 14, freqX, rowY[1]);
        knob (ids::osc3Coarse, KnobKind::Frequency, 60.0f, -7.0f, 7.0f, 1.0f, freqLbl, 14, freqX, rowY[2]);
        rocker (ids::osc3Kbd, RockerTone::Orange, true, false, 292.0f, 382.0f, 24, 54);

        // ---------- MIXER ----------
        const float volX = 818.0f;
        const float volY[3] = { 162.0f, 280.0f, 398.0f };
        const char* lvlIds[3] = { ids::osc1Level, ids::osc2Level, ids::osc3Level };
        for (int i = 0; i < 3; ++i)
            knob (lvlIds[i], KnobKind::Continuous, 50.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, volX, volY[i]);
        const char* onIds[5] = { ids::osc1On, ids::osc2On, ids::osc3On, ids::noiseOn, ids::extInOn };
        const float swY[5] = { 140.0f, 206.0f, 272.0f, 338.0f, 404.0f };
        for (int i = 0; i < 5; ++i)
            rocker (onIds[i], RockerTone::Blue, false, false, 916.0f, swY[i], 44, 26);
        knob (ids::extInLevel, KnobKind::Continuous, 46.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, 1022.0f, 196.0f);
        knob (ids::noiseLevel, KnobKind::Continuous, 46.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, 1018.0f, 356.0f);
        rocker (ids::noisePink, RockerTone::Blue, true, true, 1158.0f, 360.0f, 24, 50);

        // ---------- MODIFIERS ----------
        rocker (ids::fltEnvOn, RockerTone::Orange, false, false, 1248.0f, 142.0f, 44, 26);
        rocker (ids::kbdTrack1, RockerTone::Orange, false, false, 1248.0f, 272.0f, 44, 26);
        rocker (ids::kbdTrack2, RockerTone::Orange, false, false, 1248.0f, 328.0f, 44, 26);

        const float modX[3] = { 1345.0f, 1458.0f, 1571.0f };
        knob (ids::cutoff, KnobKind::Continuous, 48.0f, 0.0f, 1.0f, 0.0f, cutoffLbl, 8, modX[0], 172.0f);
        knob (ids::emphasis, KnobKind::Continuous, 48.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, modX[1], 172.0f);
        knob (ids::contourAmt, KnobKind::Continuous, 48.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, modX[2], 172.0f);

        const char* fltIds[3] = { ids::fltA, ids::fltD, ids::fltS };
        const char* ampIds[3] = { ids::ampA, ids::ampD, ids::ampS };
        for (int i = 0; i < 3; ++i)
        {
            knob (fltIds[i], KnobKind::Continuous, 48.0f, 0.0f, 1.0f, 0.0f,
                  i < 2 ? timeLbl : zeroTen, 10, modX[i], 292.0f);
            knob (ampIds[i], KnobKind::Continuous, 48.0f, 0.0f, 1.0f, 0.0f,
                  i < 2 ? timeLbl : zeroTen, 10, modX[i], 440.0f);
        }

        // ---------- OUTPUT + POWER STRIP ----------
        knob (ids::volume, KnobKind::Continuous, 50.0f, 0.0f, 1.0f, 0.0f, zeroTen, 10, 1688.0f, 164.0f);
        rocker (ids::mainOutput, RockerTone::Blue, false, false, 1772.0f, 158.0f, 44, 26);
        auto a440 = std::make_unique<MomentaryRocker> ([this]
        {
            if (auto* par = proc.apvts.getParameter (ids::masterTune))
            {
                par->beginChangeGesture();
                par->setValueNotifyingHost (par->convertTo0to1 (0.0f));
                par->endChangeGesture();
                proc.setManual (true);
                refreshControls();
            }
        }, RockerTone::Blue);
        own (std::move (a440), 1728 - 23, 262 - 14, 46, 28);
        rocker (ids::mainOutput, RockerTone::Black, true, false, 1858.0f, 284.0f, 24, 44);

        // ---------- WHEELS + KEYBOARD ----------
        auto pw = std::make_unique<WheelControl> (proc, true);
        pitchWheel = own (std::move (pw), 42, 616, 44, 196);
        auto mw = std::make_unique<WheelControl> (proc, false);
        modWheel = own (std::move (mw), 98, 616, 44, 196);

        ed.addAndMakeVisible (keyboard);
        keyboard.setBounds ((int) kKeyX, (int) kKeyY, (int) kKeyW, (int) kKeyH);

        // ---------- EXT drawer controls ----------
        auto addMiniKnob = [this] (const char* id, const String& cap, float lo, float hi, float step,
                                   std::function<String (float)> fmt, int cx)
        {
            auto mk = std::make_unique<MiniKnob> (proc, id, cap, lo, hi, step, std::move (fmt));
            MiniKnob* raw = own (std::move (mk), cx - 78, 642, 156, 140);
            controls.push_back (raw);
            extControls.push_back (raw);
        };
        auto addMiniCycle = [this] (const char* id, const String& cap, StringArray labs, int cx)
        {
            auto mc = std::make_unique<MiniCycle> (proc, id, cap, std::move (labs));
            MiniCycle* raw = own (std::move (mc), cx - 75, 662, 150, 110);
            controls.push_back (raw);
            extControls.push_back (raw);
        };
        auto addMiniToggle = [this] (const char* id, const String& cap, RockerTone tone,
                                     const String& offTxt, const String& onTxt, int cx)
        {
            auto mt = std::make_unique<MiniToggle> (proc, id, cap, tone, offTxt, onTxt);
            MiniToggle* raw = own (std::move (mt), cx - 70, 656, 140, 116);
            controls.push_back (raw);
            extControls.push_back (raw);
        };

        const int cx0 = 124;
        const int dx = 188;
        addMiniKnob (ids::bendRange, "PITCH BEND RANGE", 1.0f, 12.0f, 1.0f,
                     [] (float v) { return String ((int) std::lround (v)) + " ST"; }, cx0 + 0 * dx);
        addMiniKnob (ids::modAmount, "MOD WHEEL AMOUNT", 0.0f, 1.0f, 0.0f,
                     [] (float v) { return String ((int) std::lround (v * 100.0f)) + "%"; }, cx0 + 1 * dx);
        addMiniCycle (ids::modTarget, "MOD TARGET", { "PITCH", "FILTER", "BOTH" }, cx0 + 2 * dx);
        addMiniKnob (ids::lfoRate, "LFO RATE", 0.0f, 1.0f, 0.0f,
                     [] (float v) { return String (mapLfoHz (v), 2) + " Hz"; }, cx0 + 3 * dx);
        addMiniKnob (ids::lfoAmount, "LFO AMOUNT", 0.0f, 1.0f, 0.0f,
                     [] (float v) { return String ((int) std::lround (v * 100.0f)) + "%"; }, cx0 + 4 * dx);
        addMiniKnob (ids::osc2Fine, "OSC 2 FINE", -100.0f, 100.0f, 0.0f,
                     [] (float v) { return String ((int) std::lround (v)) + " C"; }, cx0 + 5 * dx);
        addMiniKnob (ids::osc3Fine, "OSC 3 FINE", -100.0f, 100.0f, 0.0f,
                     [] (float v) { return String ((int) std::lround (v)) + " C"; }, cx0 + 6 * dx);
        addMiniToggle (ids::osc2Sync, "OSC 2 SYNC", RockerTone::Orange, "OFF", "ON", cx0 + 7 * dx);
        addMiniToggle (ids::osc3Sync, "OSC 3 SYNC", RockerTone::Orange, "OFF", "ON", cx0 + 8 * dx);
        addMiniToggle (ids::glideOn, "GLIDE", RockerTone::Blue, "OFF", "ON", cx0 + 9 * dx);

        for (auto* c : extControls) c->setVisible (false);

        refreshControls();
        lastPower = proc.readParams().mainOutput;
        setExtOpen (false);
    }

    void tick()
    {
        for (auto* c : controls) c->refresh();
        keyboard.repaint();
        if (pitchWheel) pitchWheel->repaint();
        if (modWheel) modWheel->repaint();
        if (patchScreen) patchScreen->repaint();
        if (manualBtn) manualBtn->setActive (proc.isManual());

        const bool pwr = proc.readParams().mainOutput;
        const bool ovl = proc.uiOverload() > 0.95f;
        if (pwr != lastPower || ovl != lastOverload)
        {
            lastPower = pwr;
            lastOverload = ovl;
            ed.repaint();
        }
    }

    void paint (Graphics& g)
    {
        // Walnut cabinet.
        g.drawImageAt (woodTex, 0, 0);

        // Top rail seam / screws.
        g.setColour (Colour (0xcc140a05));
        g.drawLine (0.0f, kTopRailY, kW, kTopRailY, 1.4f);
        g.setColour (Colour (0x55e0a36f));
        g.drawLine (0.0f, kTopRailY + 1.4f, kW, kTopRailY + 1.4f, 0.8f);
        drawScrew (g, 360.0f, 49.0f);
        drawScrew (g, 960.0f, 49.0f);
        drawScrew (g, 1560.0f, 49.0f);

        // Cast aluminium panel.
        g.drawImageAt (panelTex, (int) kPanelX, (int) kPanelY);
        g.setColour (Colour (0xff2e3235));
        g.drawRect (kPanelX, kPanelY, kPanelW, kPanelH, 1.6f);
        g.setColour (Colour (0xaa000000));
        g.drawRect (kPanelX - 1.5f, kPanelY - 1.5f, kPanelW + 3.0f, kPanelH + 3.0f, 1.5f);

        // Separator lines.
        const float sepTop = 74.0f, sepBot = 544.0f;
        auto vLine = [&g, sepTop, sepBot] (float x)
        {
            g.setColour (Colour (0x99000000));
            g.drawLine (x + 1.2f, sepTop, x + 1.2f, sepBot, 1.8f);
            g.setColour (cSilk.withAlpha (0.83f));
            g.drawLine (x, sepTop, x, sepBot, 1.6f);
        };
        vLine (kSep1); vLine (kSep2); vLine (kSep3); vLine (kSep4); vLine (kSep5);

        // Section titles along the bottom edge, as on the original panel.
        const float titleY = 503.0f, titleH = 38.0f;
        silkText (g, "CONTROLLERS", kPanelX, titleY, kSep1 - kPanelX, titleH, 22.0f, true, Justification::centred, true);
        silkText (g, "OSCILLATOR BANK", kSep1, titleY, kSep2 - kSep1, titleH, 22.0f, true, Justification::centred, true);
        silkText (g, "MIXER", kSep2, titleY, kSep3 - kSep2, titleH, 24.0f, true, Justification::centred, true);
        silkText (g, "MODIFIERS", kSep3, titleY, kSep4 - kSep3, titleH, 23.0f, true, Justification::centred, true);
        silkText (g, "OUTPUT", kSep4, titleY, kSep5 - kSep4, titleH, 21.0f, true, Justification::centred, true);

        // ---------- CONTROLLERS silkscreen ----------
        silkText (g, "TUNE", 55.0f, 92.0f, 130.0f, 19.0f, 16.0f);
        silkText (g, "OSCILLATOR\nMODULATION", 167.0f, 104.0f, 116.0f, 38.0f, 11.0f);
        silkText (g, "ON", 195.0f, 187.0f, 60.0f, 15.0f, 10.2f);
        silkText (g, "GLIDE", 4.0f, 276.0f, 120.0f, 19.0f, 16.0f);
        silkText (g, "MODULATION MIX", 114.0f, 274.0f, 172.0f, 19.0f, 13.0f);

        // ---------- OSCILLATOR BANK silkscreen ----------
        silkText (g, "RANGE", 325.0f, 72.0f, 94.0f, 18.0f, 14.0f);
        silkText (g, "OSCILLATOR-1\nFREQUENCY", 426.0f, 86.0f, 180.0f, 44.0f, 16.0f);
        silkText (g, "WAVEFORM", 584.0f, 84.0f, 132.0f, 17.0f, 13.4f);
        silkText (g, "OSCILLATOR-2", 416.0f, 184.0f, 200.0f, 22.0f, 16.8f);
        silkText (g, "OSCILLATOR-3", 416.0f, 320.0f, 200.0f, 21.0f, 16.2f);
        silkText (g, "OSC. 3\nCONTROL", 258.0f, 310.0f, 68.0f, 38.0f, 9.4f);
        silkText (g, "ON", 266.0f, 413.0f, 52.0f, 15.0f, 10.2f);

        // ---------- MIXER silkscreen ----------
        silkText (g, "VOLUME", 762.0f, 78.0f, 112.0f, 19.0f, 14.4f);
        for (int i = 0; i < 5; ++i)
            silkText (g, "ON", 886.0f, 140.0f + (float) i * 66.0f + 15.0f, 60.0f, 14.0f, 9.8f);
        silkText (g, "EXTERNAL\nINPUT VOLUME", 958.0f, 88.0f, 128.0f, 40.0f, 11.2f);
        silkText (g, "OVERLOAD", 1072.0f, 151.0f, 100.0f, 16.0f, 10.8f);
        silkText (g, "NOISE VOLUME", 956.0f, 274.0f, 124.0f, 17.0f, 13.2f);
        silkText (g, "WHITE", 1122.0f, 304.0f, 72.0f, 16.0f, 11.2f);
        silkText (g, "PINK", 1122.0f, 391.0f, 72.0f, 16.0f, 11.2f);

        // ---------- MODIFIERS silkscreen ----------
        silkText (g, "FILTER\nMODULATION", 1192.0f, 90.0f, 112.0f, 36.0f, 11.0f);
        silkText (g, "ON", 1218.0f, 158.0f, 60.0f, 14.0f, 10.0f);
        silkText (g, "KEYBOARD\nCONTROL", 1192.0f, 204.0f, 112.0f, 36.0f, 11.0f);
        silkText (g, "1", 1211.0f, 264.0f, 14.0f, 16.0f, 11.2f, true, Justification::centred);
        silkText (g, "ON", 1218.0f, 286.0f, 60.0f, 14.0f, 10.0f);
        silkText (g, "2", 1211.0f, 320.0f, 14.0f, 16.0f, 11.2f, true, Justification::centred);
        silkText (g, "ON", 1218.0f, 342.0f, 60.0f, 14.0f, 10.0f);

        silkText (g, "CUTOFF\nFREQUENCY", 1283.0f, 80.0f, 124.0f, 36.0f, 13.0f);
        silkText (g, "FILTER\nEMPHASIS", 1396.0f, 80.0f, 124.0f, 36.0f, 13.0f);
        silkText (g, "AMOUNT\nOF CONTOUR", 1509.0f, 80.0f, 124.0f, 36.0f, 13.0f);
        silkText (g, "ATTACK TIME", 1283.0f, 217.0f, 124.0f, 18.0f, 12.8f);
        silkText (g, "DECAY TIME", 1396.0f, 217.0f, 124.0f, 18.0f, 12.8f);
        silkText (g, "SUSTAIN LEVEL", 1509.0f, 217.0f, 124.0f, 18.0f, 12.8f);

        g.setColour (cSilk.withAlpha (0.72f));
        g.drawLine (1296.0f, 346.5f, kSep4 - 2.0f, 346.5f, 1.3f);
        silkText (g, "LOUDNESS CONTOUR", 1306.0f, 349.0f, 310.0f, 16.0f, 13.2f);

        silkText (g, "ATTACK TIME", 1283.0f, 367.0f, 124.0f, 17.0f, 12.4f);
        silkText (g, "DECAY TIME", 1396.0f, 367.0f, 124.0f, 17.0f, 12.4f);
        silkText (g, "SUSTAIN LEVEL", 1509.0f, 367.0f, 124.0f, 17.0f, 12.4f);

        // ---------- OUTPUT + POWER silkscreen ----------
        silkText (g, "VOLUME", 1638.0f, 80.0f, 100.0f, 18.0f, 14.0f);
        silkText (g, "MAIN\nOUTPUT", 1740.0f, 106.0f, 64.0f, 32.0f, 10.2f);
        silkText (g, "ON", 1742.0f, 173.0f, 60.0f, 14.0f, 9.8f);
        silkText (g, "A-440", 1696.0f, 225.0f, 64.0f, 16.0f, 11.4f);
        silkText (g, "ON", 1698.0f, 277.0f, 60.0f, 14.0f, 9.8f);
        silkText (g, "PHONES", 1652.0f, 375.0f, 104.0f, 18.0f, 13.0f);
        silkText (g, "POWER", 1822.0f, 212.0f, 72.0f, 16.0f, 11.2f);
        silkText (g, "ON", 1830.0f, 308.0f, 56.0f, 14.0f, 9.2f);

        // Overload lamp and detailed phone jack.
        drawLed (g, 1122.0f, 206.0f, 7.4f, lastOverload, Colour (0xffff6f2d), Colour (0xff2a1710));
        drawJack (g, 1704.0f, 420.0f, 19.0f);

        // Power jewel.
        drawLed (g, 1858.0f, 194.0f, 9.4f, lastPower, cLedRed, cLedOff);

        // ---------- Front lip + badge ----------
        g.setColour (Colour (0xcc000000));
        g.fillRect (0.0f, kLipY, kW, 2.0f);
        g.setGradientFill (ColourGradient (Colour (0x33000000), 0.0f, kLipY + 2.0f,
                                           Colour (0x00000000), 0.0f, kLipY + 12.0f, false));
        g.fillRect (0.0f, kLipY + 2.0f, kW, 10.0f);

        const Rectangle<float> badge (1552.0f, 558.0f, 224.0f, 34.0f);
        g.setColour (Colour (0xaa000000));
        g.fillRoundedRectangle (badge.translated (1.5f, 2.5f), 3.0f);
        g.setGradientFill (ColourGradient (Colour (0xff26282a), badge.getX(), badge.getY(),
                                           Colour (0xff121314), badge.getX(), badge.getBottom(), false));
        g.fillRoundedRectangle (badge, 3.0f);
        g.setColour (Colour (0xff4b4e50));
        g.drawRoundedRectangle (badge.reduced (0.6f), 3.0f, 1.0f);
        drawScrew (g, badge.getX() + 9.0f, badge.getCentreY(), 3.0f);
        drawScrew (g, badge.getRight() - 9.0f, badge.getCentreY(), 3.0f);
        const Font logoFont = Font (FontOptions ("Arial Rounded MT Bold", 23.0f, Font::bold));
        g.setFont (logoFont);
        g.setColour (Colour (0xffe9e7e0));
        g.drawText ("moog", Rectangle<float> (badge.getX() + 20.0f, badge.getY() + 1.0f, 105.0f, badge.getHeight()),
                    Justification::centredLeft, false);
        g.setColour (Colour (0x66e9e7e0));
        g.drawLine (badge.getX() + 128.0f, badge.getY() + 8.0f, badge.getX() + 128.0f, badge.getBottom() - 8.0f, 1.0f);
        silkText (g, "minimoog", badge.getX() + 136.0f, badge.getY() + 2.0f, 78.0f, badge.getHeight(),
                  13.5f, true, Justification::centredLeft, false, 0.92f);

        // Keybed / wheel cheek surroundings.
        g.setColour (Colour (0xff0c0b0a));
        g.fillRect (kKeyX, 596.0f, kKeyW, 8.0f);
        g.setColour (Colour (0x99000000));
        g.fillRect (0.0f, 596.0f, kKeyX, 1.6f);
        // Wheel plate in the left cheek.
        const Rectangle<float> wheelPlate (28.0f, 606.0f, 116.0f, 220.0f);
        g.setColour (Colour (0xaa000000));
        g.fillRoundedRectangle (wheelPlate.translated (1.5f, 2.5f), 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xff232425), wheelPlate.getX(), wheelPlate.getY(),
                                           Colour (0xff0e0f10), wheelPlate.getX(), wheelPlate.getBottom(), false));
        g.fillRoundedRectangle (wheelPlate, 4.0f);
        g.setColour (Colour (0xff4f5153));
        g.drawRoundedRectangle (wheelPlate.reduced (0.6f), 4.0f, 1.1f);
        drawScrew (g, 38.0f, 616.0f, 3.6f);
        drawScrew (g, 134.0f, 616.0f, 3.6f);
        drawScrew (g, 38.0f, 816.0f, 3.6f);
        drawScrew (g, 134.0f, 816.0f, 3.6f);

        // Bottom lip shadow below keys.
        g.setColour (Colour (0x99000000));
        g.fillRect (0.0f, 826.0f, kW, 3.0f);
        g.setColour (Colour (0x552f160a));
        g.fillRect (0.0f, 829.0f, kW, 11.0f);

        // ---------- EXT drawer overlay ----------
        if (extOpen)
        {
            const Rectangle<float> dr (18.0f, 596.0f, 1884.0f, 238.0f);
            g.setColour (Colour (0xff0f1113));
            g.fillRect (dr);
            g.drawImage (panelTex, (int) dr.getX(), (int) dr.getY(), (int) dr.getWidth(), (int) dr.getHeight(),
                         0, 0, panelTex.getWidth(), 238, false);
            g.setColour (Colour (0xff4a4e52));
            g.drawRect (dr, 1.5f);
            silkText (g, "EXTENDED CONTROLS", 46.0f, 604.0f, 260.0f, 24.0f, 15.0f, true, Justification::centredLeft);
            silkText (g, "PLUGIN-ONLY PARAMETERS  ·  HARDWARE PANEL REMAINS FAITHFUL TO MODEL D",
                      980.0f, 606.0f, 880.0f, 20.0f, 9.4f, true, Justification::centredRight, false, 0.62f);
            g.setColour (cSilk.withAlpha (0.35f));
            g.drawLine (40.0f, 634.0f, 1878.0f, 634.0f, 1.0f);
        }
    }
};

//==============================================================================
MoogEditor::MoogEditor (MoogProcessor& processor)
    : AudioProcessorEditor (&processor)
{
    setOpaque (true);
    setSize ((int) kW, (int) kH);
    setResizable (false, false);
    impl = std::make_unique<Impl> (*this, processor);
    startTimerHz (30);
}

MoogEditor::~MoogEditor()
{
    stopTimer();
    impl.reset();
}

void MoogEditor::setExtOpen (bool shouldOpen)
{
    if (impl != nullptr) impl->setExtOpen (shouldOpen);
}

void MoogEditor::paint (Graphics& g)
{
    if (impl) impl->paint (g);
}

void MoogEditor::resized()
{
    // Fixed 1920 x 840 layout; child bounds are assigned once in Impl::build().
}

void MoogEditor::timerCallback()
{
    if (impl) impl->tick();
}