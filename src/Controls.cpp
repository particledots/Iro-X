#include "Controls.h"
#include "Parameters.h"
#include <IroxFontData.h>

using namespace IroxStyle;

// ------------------------------------------------------------------------------------------------ fonts

namespace
{
    juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
    struct Faces
    {
        juce::Typeface::Ptr regular = load (IroxFontData::SpaceGroteskRegular_ttf, IroxFontData::SpaceGroteskRegular_ttfSize);
        juce::Typeface::Ptr medium  = load (IroxFontData::SpaceGroteskMedium_ttf, IroxFontData::SpaceGroteskMedium_ttfSize);
        juce::Typeface::Ptr title   = load (IroxFontData::MarcellusRegular_ttf, IroxFontData::MarcellusRegular_ttfSize);
    };
    Faces& faces() { static Faces f; return f; }

    juce::Font make (juce::Typeface::Ptr face, float size, float spacing)
    {
        // If a font could not be read for any reason, fall back to the system font rather than draw nothing.
        juce::FontOptions o = face != nullptr ? juce::FontOptions (face) : juce::FontOptions();
        juce::Font f (o.withPointHeight (size));
        if (spacing > 0.0f)
            f = f.withExtraKerningFactor (spacing / f.getHeight());
        return f;
    }
}

juce::Font IroxStyle::font (float size, bool medium, float spacing)
{
    return make (medium ? faces().medium : faces().regular, size, spacing);
}

juce::Font IroxStyle::titleFont() { return make (faces().title, titleSize, 8.0f); }

// ------------------------------------------------------------------------------------------------ look

IroxLookAndFeel::IroxLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, menu());
    setColour (juce::PopupMenu::textColourId, text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, lampFill());
    setColour (juce::PopupMenu::highlightedTextColourId, text());
    setColour (juce::ComboBox::textColourId, text());
    setColour (juce::ComboBox::backgroundColourId, panel());
    setColour (juce::ComboBox::outlineColourId, gold());
    setColour (juce::ComboBox::arrowColourId, gold());
    setColour (juce::Slider::textBoxTextColourId, muted());
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, lampFill());
    setColour (juce::Label::textColourId, muted());
    setColour (juce::Label::textWhenEditingColourId, text());
    setColour (juce::Label::backgroundWhenEditingColourId, menu());
    setColour (juce::TextEditor::textColourId, text());
    setColour (juce::TextEditor::backgroundColourId, menu());
    setColour (juce::TextEditor::highlightColourId, lampFill());
    setColour (juce::TextEditor::highlightedTextColourId, text());
    setColour (juce::TextEditor::focusedOutlineColourId, gold());
    setColour (juce::CaretComponent::caretColourId, text());
}

juce::Slider::SliderLayout IroxLookAndFeel::getSliderLayout (juce::Slider& s)
{
    if (auto* k = dynamic_cast<IroxKnob*> (&s))
    {
        juce::Slider::SliderLayout l;
        l.sliderBounds = { (k->boxWidth - k->ring) / 2, 0, k->ring, k->ring };
        l.textBoxBounds = { 0, k->valueTop, k->boxWidth, 15 };
        return l;
    }
    if (dynamic_cast<IroxAmount*> (&s) != nullptr)
    {
        juce::Slider::SliderLayout l;
        l.sliderBounds = s.getLocalBounds();
        return l;
    }
    return juce::LookAndFeel_V4::getSliderLayout (s);
}

void IroxLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end,
                                        juce::Slider&)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float u = juce::jmin (r.getWidth(), r.getHeight()) / 62.0f;
    const auto c = r.getCentre();
    auto disc = [&] (float radius, juce::Colour fill, juce::Colour line, float lw)
    {
        g.setColour (fill);
        g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (line);
        g.drawEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f, lw);
    };
    disc (22.0f * u, skirt(), skirtLine(), 1.2f * u);
    disc (16.0f * u, cap(), capLine(), 0.8f * u);
    const float a = start + pos * (end - start);
    const float sx = std::sin (a), sy = -std::cos (a);
    juce::Path p;
    p.startNewSubPath (c.x + 5.0f * u * sx, c.y + 5.0f * u * sy);
    p.lineTo (c.x + 15.0f * u * sx, c.y + 15.0f * u * sy);
    g.setColour (pointer());
    g.strokePath (p, juce::PathStrokeType (2.0f * u, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void IroxLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                                        juce::Slider::SliderStyle style, juce::Slider& s)
{
    if (dynamic_cast<IroxAmount*> (&s) == nullptr)
    {
        juce::LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
        return;
    }
    const auto r = s.getLocalBounds().toFloat().reduced (0.5f);
    const float radius = r.getHeight() * 0.5f;
    const float amount = (float) s.valueToProportionOfLength (s.getValue());
    if (amount > 0.0f)
    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path clip;
        clip.addRoundedRectangle (r, radius);
        g.reduceClipRegion (clip);
        g.setColour (gold().withAlpha (0.38f));
        g.fillRect (r.withWidth (r.getWidth() * amount));
    }
    g.setColour (gold());
    g.drawRoundedRectangle (r, radius, 0.7f);
    textIn (g, s.getTextFromValue (s.getValue()).toUpperCase(), font (9.5f, false, 1.0f), r.getCentreX(),
            r.getCentreY() + 3.5f, text());
}

void IroxLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (gold());
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 0.8f);
    juce::Path chevron;
    const float cx = (float) w - 14.0f, cy = (float) h * 0.5f;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.5f);
    chevron.lineTo (cx, cy + 2.5f);
    chevron.lineTo (cx + 4.0f, cy - 2.5f);
    g.strokePath (chevron, juce::PathStrokeType (0.9f));
}

void IroxLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBorderSize (juce::BorderSize<int> (0));
    label.setBounds (6, 0, box.getWidth() - 24, box.getHeight());
    label.setJustificationType (juce::Justification::centred);
    label.setFont (font (11.0f, false, 1.0f));
    label.setColour (juce::Label::textColourId, text());
}

// ------------------------------------------------------------------------------------------------ knob

IroxKnob::IroxKnob (float x, float y, int r, int top, int width)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow),
      cx (x), cy (y), ring (r), valueTop (top), boxWidth (width)
{
    setRotaryParameters (juce::degreesToRadians (-135.0f) + juce::MathConstants<float>::twoPi,
                         juce::degreesToRadians (135.0f) + juce::MathConstants<float>::twoPi, true);
    setTextBoxStyle (juce::Slider::TextBoxBelow, false, width, 15);
}

void IroxKnob::place()
{
    setBounds (juce::roundToInt (cx) - boxWidth / 2, juce::roundToInt (cy) - ring / 2, boxWidth, valueTop + 15);
}

// ------------------------------------------------------------------------------------------------ choices

IroxChoice::IroxChoice (juce::RangedAudioParameter& p, juce::StringArray l, Kind k)
    : labels (std::move (l)), kind (k),
      attachment (p, [this] (float v) { selected = juce::roundToInt (v); repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
}

int IroxChoice::indexAt (juce::Point<int> p) const
{
    if (kind == Kind::List)
        return getLocalBounds().contains (p) ? juce::jlimit (0, labels.size() - 1, p.y * labels.size() / getHeight()) : -1;
    const auto q = (p + getPosition()).toFloat();
    for (int i = 0; i < labels.size(); ++i)
    {
        const float half = i == selected ? slotPillW * 0.5f : 20.0f;
        if (std::abs (q.x - slotX (i)) <= half && std::abs (q.y - pathY) <= 18.0f) return i;
    }
    return -1;
}

juce::Point<int> IroxChoice::pointFor (int i) const
{
    if (kind == Kind::List) return { 10, (2 * i + 1) * getHeight() / (2 * labels.size()) };
    return juce::Point<int> (juce::roundToInt (slotX (i)), juce::roundToInt (pathY)) - getPosition();
}

bool IroxChoice::hitTest (int x, int y) { return indexAt ({ x, y }) >= 0; }

void IroxChoice::clickAt (juce::Point<int> p)
{
    const int i = indexAt (p);
    if (i >= 0 && isEnabled()) attachment.setValueAsCompleteGesture ((float) i);
}

void IroxChoice::mouseDown (const juce::MouseEvent& e) { clickAt (e.getPosition()); }

void IroxChoice::paint (juce::Graphics& g)
{
    if (kind == Kind::List)
    {
        const float rowH = (float) getHeight() / (float) labels.size();
        for (int i = 0; i < labels.size(); ++i)
        {
            const float cy = rowH * ((float) i + 0.5f);
            const bool on = selected == i;
            drawLamp (g, 9.0f, cy, on, on ? 3.2f : 3.0f);
            textIn (g, labels[i], font (10.5f, false, 1.0f), 20.0f, cy + 4.0f, on ? text() : muted(), juce::Justification::centredLeft);
        }
        return;
    }
    const float ox = (float) getX(), y = pathY - (float) getY();
    for (int i = 0; i < labels.size(); ++i)
    {
        const float x = slotX (i) - ox;
        if (i == selected)
        {
            const juce::Rectangle<float> r (x - slotPillW * 0.5f, y - 15.0f, slotPillW, 30.0f);
            g.setColour (lampFill());
            g.fillRoundedRectangle (r, 15.0f);
            g.setColour (lamp());
            g.drawRoundedRectangle (r, 15.0f, 1.3f);
            drawLamp (g, r.getX() + 11.0f, y, true, 2.4f);
            textIn (g, "FILTER + VCA", font (9.5f, false, 0.8f), x + 7.0f, y + 3.5f, text());
            textIn (g, labels[i], font (11.0f), x, y + 31.0f, lampText());
        }
        else
        {
            g.setColour (skirt());
            g.fillEllipse (x - 10.0f, y - 10.0f, 20.0f, 20.0f);
            g.setColour (gold());
            g.drawEllipse (x - 10.0f, y - 10.0f, 20.0f, 20.0f, 1.1f);
            textIn (g, labels[i], font (11.0f), x, y + 4.0f, text());
        }
    }
}

// ------------------------------------------------------------------------------------------------ modulation type names

IroxTypeNames::IroxTypeNames (juce::RangedAudioParameter& p, float x, float y)
    : kx (x), ky (y),
      attachment (p, [this] (float v)
                  {
                      const int i = juce::jlimit (0, 6, (int) std::lround (v * 6.0f));
                      if (i != selected) { selected = i; repaint(); }
                  }, nullptr)
{
    setInterceptsMouseClicks (false, false);
    attachment.sendInitialUpdate();
}

juce::Rectangle<int> IroxTypeNames::areaFor (float x, float y)
{
    return { juce::roundToInt (x) - 108, juce::roundToInt (y) - 52, 216, 94 };
}

void IroxTypeNames::paint (juce::Graphics& g)
{
    const float x0 = kx - (float) getX(), y0 = ky - (float) getY();
    for (int i = 0; i < 7; ++i)
    {
        const float a = juce::degreesToRadians (-135.0f + 45.0f * (float) i);
        const float x = x0 + 41.0f * std::sin (a), y = y0 - 41.0f * std::cos (a) + (i == 3 ? 0.0f : 4.0f);
        const auto just = i == 3 ? juce::Justification::centred : (i < 3 ? juce::Justification::centredRight : juce::Justification::centredLeft);
        textIn (g, juce::String (irox_params::modTypeNames()[i]).toUpperCase(), font (9.5f, false, 0.6f), x, y,
                i == selected ? lampText() : muted(), just);
    }
}

// ------------------------------------------------------------------------------------------------ round button

IroxRoundButton::IroxRoundButton (const juce::String& label) : juce::Button (label) { setButtonText (label); }

void IroxRoundButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const float cx = 20.0f, cy = (float) getHeight() * 0.5f, r = radius;
    const bool lit = down || frames > 0;
    if (lit)
    {
        g.setColour (lamp().withAlpha (0.18f));
        g.fillEllipse (cx - 17.0f, cy - 17.0f, 34.0f, 34.0f);
    }
    g.setColour (lit ? lampFill() : skirt());
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (lit ? lamp() : (over ? goldText() : gold()));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, lit ? 1.4f : 1.1f);
    textIn (g, getButtonText().toUpperCase(), font (11.0f, false, 1.6f), cx + r + 9.0f, cy + 4.0f, IroxStyle::text(), juce::Justification::centredLeft);
}
