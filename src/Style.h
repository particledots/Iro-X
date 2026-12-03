// Colours, fonts and text helpers of the "gold sections" look (taken from the particledots Anamnesis panel, 0.3.1):
// black panel, gold hairline frames and flow lines, cream knob caps on black skirts, blue lamps as the only colour
// (meaning on or chosen), spaced capitals, the title in Marcellus.

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace IroxStyle
{
    inline juce::Colour panel()       { return juce::Colour (0xFF0B0B0C); }
    inline juce::Colour gold()        { return juce::Colour (0xFFB08D57); }
    inline juce::Colour goldText()    { return juce::Colour (0xFFD4B27A); }
    inline juce::Colour text()        { return juce::Colour (0xFFE8E1D0); }
    inline juce::Colour soft()        { return juce::Colour (0xFFB5AC98); }
    inline juce::Colour muted()       { return juce::Colour (0xFFA39886); }
    inline juce::Colour lamp()        { return juce::Colour (0xFF4C9BFF); }
    inline juce::Colour lampText()    { return juce::Colour (0xFF7DB6FF); }
    inline juce::Colour lampFill()    { return juce::Colour (0xFF1B3A66); }
    inline juce::Colour skirt()       { return juce::Colour (0xFF121212); }
    inline juce::Colour skirtLine()   { return juce::Colour (0xFF2E2A22); }
    inline juce::Colour cap()         { return juce::Colour (0xFFE9E2D2); }
    inline juce::Colour capLine()     { return juce::Colour (0xFFBFB6A2); }
    inline juce::Colour pointer()     { return juce::Colour (0xFF161514); }
    inline juce::Colour menu()        { return juce::Colour (0xFF16161A); }

    // The panel is designed at 1180 x 628 units and scaled to the window.
    inline constexpr int panelW = 1180, panelH = 628;

    // The title is centred at x = 590 and must stay between these two x positions at every size (inside the two gold
    // ornament lines; checked by the plugin test, also in the drawn pixels).
    inline constexpr float titleLeft = 520.0f, titleRight = 660.0f, titleSize = 26.0f, titleBaseline = 38.0f;
    inline constexpr float ornamentLeftEnd = 512.0f, ornamentRightStart = 668.0f;

    // Space Grotesk (built in, so every Mac and the test measure the same). spacing = extra letter spacing in units.
    juce::Font font (float size, bool medium = false, float spacing = 0.0f);
    juce::Font titleFont();     // Marcellus

    inline float widthOf (const juce::String& s, const juce::Font& f)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, s, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    }
    inline float titleWidth() { return widthOf ("IRO-X", titleFont()); }

    // Text centred on x (or starting / ending at x), with y as its baseline.
    inline void textIn (juce::Graphics& g, const juce::String& s, const juce::Font& f, float x, float y, juce::Colour c,
                        juce::Justification just = juce::Justification::centred)
    {
        g.setColour (c);
        g.setFont (f);
        const float asc = f.getAscent(), h = f.getHeight(), w = 1170.0f;
        juce::Rectangle<float> r;
        if (just == juce::Justification::centredLeft)       r = { x, y - asc, w, h };
        else if (just == juce::Justification::centredRight) r = { x - w, y - asc, w, h };
        else                                                r = { x - w * 0.5f, y - asc, w, h };
        g.drawText (s, r, just, false);
    }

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
}
