// The window's own controls and the look of knobs, amount bars and menus.

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include "Style.h"

class IroxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    IroxLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return IroxStyle::font (11.0f, false, 1.0f); }
    juce::Font getPopupMenuFont() override { return IroxStyle::font (13.0f); }
    juce::Font getLabelFont (juce::Label&) override { return IroxStyle::font (11.0f); }
};

// A knob: a black skirt with a cream cap and a dark pointer line, inside a gold range arc that is part of the panel's
// fixed artwork. Its value sits under the knob's name (the name is fixed artwork too) and can be clicked to type.
class IroxKnob : public juce::Slider
{
public:
    // ring: side of the arc's square; valueTop: where the value text starts, measured from the top of that square
    IroxKnob (float centreX, float centreY, int ring, int valueTop, int width);
    void place();      // sets the bounds
    float cx, cy;
    int ring, valueTop, boxWidth;
};

// The thin Mod / Rnd amount: drag sideways.
class IroxAmount : public juce::Slider
{
public:
    IroxAmount() : juce::Slider (juce::Slider::LinearBar, juce::Slider::NoTextBox) {}
};

// A choice parameter shown either as a list with a lamp per line (filter mode), or as the four places the filter can
// take on the signal path (filter position).
class IroxChoice : public juce::Component
{
public:
    enum class Kind { List, Path };
    IroxChoice (juce::RangedAudioParameter&, juce::StringArray labels, Kind);
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseDown (const juce::MouseEvent&) override;
    int selectedIndex() const { return selected; }
    void clickAt (juce::Point<int>);                   // what a click does
    juce::Point<int> pointFor (int index) const;       // where to click for a choice
    // Path: the four places, in panel units (the component covers pathBounds())
    static float slotX (int i) { return 242.0f + 232.0f * (float) i; }
    static juce::Rectangle<int> pathBounds() { return { 190, 82, 800, 58 }; }
    static constexpr float pathY = 100.0f, slotPillW = 100.0f;

private:
    int indexAt (juce::Point<int>) const;
    juce::StringArray labels;
    Kind kind;
    int selected = 0;
    juce::ParameterAttachment attachment;
};

// The names of the modulation types round the Type knob; the nearest one is written in blue. Not clickable.
class IroxTypeNames : public juce::Component
{
public:
    IroxTypeNames (juce::RangedAudioParameter&, float knobX, float knobY);
    void paint (juce::Graphics&) override;
    int selectedIndex() const { return selected; }
    static juce::Rectangle<int> areaFor (float knobX, float knobY);

private:
    float kx, ky;
    int selected = 0;
    juce::ParameterAttachment attachment;
};

// The round Randomise button: acts when let go inside it, and lights for a moment.
class IroxRoundButton : public juce::Button
{
public:
    explicit IroxRoundButton (const juce::String& label);
    void flash() { frames = 8; repaint(); }
    void tick() { if (frames > 0 && --frames == 0) repaint(); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    static constexpr float radius = 13.0f;

private:
    int frames = 0;
};
