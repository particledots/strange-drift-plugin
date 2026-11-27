// Colours, fonts and text helpers of the Strange Drift panel: the "gold sections" look of Anamnesis 0.3.1
// (approved for this plugin 2026-11-26): black panel, gold hairline frames and flow lines, cream knob caps in gold range
// arcs, blue lamps as the only colour (a light above its centre is blue, below it cream).

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace DriftStyle
{
    inline juce::Colour panel()     { return juce::Colour (0xFF0B0B0C); }
    inline juce::Colour gold()      { return juce::Colour (0xFFB08D57); }
    inline juce::Colour goldText()  { return juce::Colour (0xFFD4B27A); }
    inline juce::Colour text()      { return juce::Colour (0xFFE8E1D0); }
    inline juce::Colour soft()      { return juce::Colour (0xFFB5AC98); }
    inline juce::Colour muted()     { return juce::Colour (0xFFA39886); }
    inline juce::Colour lamp()      { return juce::Colour (0xFF4C9BFF); }
    inline juce::Colour lampFill()  { return juce::Colour (0xFF1B3A66); }
    inline juce::Colour skirt()     { return juce::Colour (0xFF121212); }
    inline juce::Colour skirtLine() { return juce::Colour (0xFF2E2A22); }
    inline juce::Colour cap()       { return juce::Colour (0xFFE9E2D2); }
    inline juce::Colour capLine()   { return juce::Colour (0xFFBFB6A2); }
    inline juce::Colour pointer()   { return juce::Colour (0xFF161514); }
    inline juce::Colour menu()      { return juce::Colour (0xFF16161A); }

    // Light colour for an output: blue above its centre, cream below.
    inline juce::Colour lightColour (double v) { return v >= 0.0 ? lamp() : text(); }

    // How strongly a light shines for a level from 0 to 1 (Ogdoad 0.2.1's curve, unchanged).
    inline float lightAlpha (double level)
    {
        return 0.10f + 0.90f * (float) std::pow (juce::jlimit (0.0, 1.0, level), 0.6);
    }

    // The panel is designed at 780 x 500 units; the editor scales it (80% to 200%).
    inline constexpr int panelW = 780, panelH = 500;

    // Layout (panel units)
    inline constexpr float frameTop = 64.5f, frameBottom = 436.5f;        // the three circuit frames
    inline constexpr float cardX[3] = { 158.5f, 363.5f, 568.5f };
    inline constexpr float cardW = 197.0f;
    inline constexpr float tripY = 92.0f, labelY = 118.0f, lightY = 144.0f, barTop = 170.0f, barH = 110.0f, ccY = 300.0f;
    inline constexpr float knobY = 350.0f, ringBig = 31.0f, ringSmall = 24.0f;
    inline constexpr float leanDx = 50.5f, nudgeDx = 147.5f;   // knob centres, from a circuit frame's left edge
    inline float columnX (int card, int col) { return cardX[card] + 36.5f + 62.0f * (float) col; }
    inline constexpr float speedX = 81.0f, speedY = 112.0f;
    inline constexpr float blendLightY = 353.0f, blendBarTop = 372.0f, blendBarH = 34.0f;
    inline constexpr float blendX[2] = { 48.5f, 114.0f };
    inline constexpr float laneTop = 54.0f, laneBottom = 441.5f;

    // The title "STRANGE DRIFT" is centred at x = 390 and must stay between these x positions at every size (inside the
    // two gold ornament lines; checked by the preview program, also in the drawn pixels).
    inline constexpr float titleLeft = 245.0f, titleRight = 535.0f, titleSize = 24.0f, titleBaseline = 33.0f;
    inline constexpr float ornamentLeftEnd = 235.0f, ornamentRightStart = 545.0f;

    // Space Grotesk and Marcellus are built in, so every Mac and the checks measure the same.
    juce::Font font (float size, bool medium = false, float spacing = 0.0f);
    juce::Font titleFont();

    inline void textIn (juce::Graphics& g, const juce::String& s, const juce::Font& f, float x, float y, juce::Colour c,
                        juce::Justification just)
    {
        g.setColour (c);
        g.setFont (f);
        const float asc = f.getAscent(), h = f.getHeight();
        const float w = 600.0f;
        juce::Rectangle<float> r;
        if (just == juce::Justification::centredLeft)       r = { x, y - asc, w, h };
        else if (just == juce::Justification::centredRight) r = { x - w, y - asc, w, h };
        else                                                 r = { x - w * 0.5f, y - asc, w, h };
        g.drawText (s, r, just, false);
    }

    // Text centred on x (or starting / ending at x), y = its baseline.
    inline void textAt (juce::Graphics& g, const juce::String& s, float x, float y, juce::Colour c, float size = 11.0f,
                        juce::Justification just = juce::Justification::centred, float spacing = 0.0f)
    {
        textIn (g, s, font (size, false, spacing), x, y, c, just);
    }

    inline float widthOf (const juce::String& s, const juce::Font& f)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, s, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    }
    inline float textWidth (const juce::String& s, float size, float spacing = 0.0f) { return widthOf (s, font (size, false, spacing)); }
    inline float titleWidth() { return widthOf ("STRANGE DRIFT", titleFont()); }

    // A lamp: lit = blue with a soft halo; off = a thin ring.
    inline void drawLamp (juce::Graphics& g, float cx, float cy, bool lit, float r = 3.2f)
    {
        if (lit)
        {
            g.setColour (lamp().withAlpha (0.22f));
            g.fillEllipse (cx - r * 2.2f, cy - r * 2.2f, r * 4.4f, r * 4.4f);
            g.setColour (lamp());
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        }
        else
        {
            g.setColour (muted());
            g.drawEllipse (cx - r + 0.3f, cy - r + 0.3f, r * 2.0f - 0.6f, r * 2.0f - 0.6f, 0.9f);
        }
    }

    // A round light with a soft halo; its level 0 to 1 decides how brightly it shines.
    inline void drawLight (juce::Graphics& g, float cx, float cy, float radius, juce::Colour colour, double level)
    {
        const float lv = (float) juce::jlimit (0.0, 1.0, level);
        if (lv > 0.15f)
        {
            g.setColour (colour.withAlpha (0.10f * lv));
            g.fillEllipse (cx - radius - 5.0f, cy - radius - 5.0f, 2.0f * (radius + 5.0f), 2.0f * (radius + 5.0f));
            g.setColour (colour.withAlpha (0.18f * lv));
            g.fillEllipse (cx - radius - 3.0f, cy - radius - 3.0f, 2.0f * (radius + 3.0f), 2.0f * (radius + 3.0f));
        }
        g.setColour (skirt());
        g.fillEllipse (cx - radius, cy - radius, 2.0f * radius, 2.0f * radius);
        g.setColour (skirtLine());
        g.drawEllipse (cx - radius, cy - radius, 2.0f * radius, 2.0f * radius, 1.0f);
        g.setColour (colour.withAlpha (lightAlpha (lv)));
        g.fillEllipse (cx - radius, cy - radius, 2.0f * radius, 2.0f * radius);
    }
}
