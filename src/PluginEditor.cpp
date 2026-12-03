#include "PluginEditor.h"

using namespace IroxStyle;

namespace
{
    // Section frames: five of 224 units, 8 apart
    constexpr float kSectionX[5] = { 126.0f, 358.0f, 590.0f, 822.0f, 1054.0f };      // centres
    constexpr float kRow1 = 222.0f, kRow2 = 378.0f, kColumn = 54.0f, kTypeY = 386.0f;
    constexpr float kRing = 31.0f, kSmallRing = 23.0f;
    constexpr float kInputX = 54.0f, kOutputX = 1126.0f, kPathY = 100.0f;
    // Flow lines under the sections
    constexpr float kSectionBottom = 494.0f, kModY = 509.0f, kRndY = 525.0f, kRiser = 14.0f;
    constexpr float kButtonX = 54.0f, kButtonY = 567.0f;
    constexpr float kTempoX = 246.0f, kTempoY = 562.0f, kTempoRoom = 480.0f;

    void stroke (juce::Graphics& g, const juce::Path& p, bool dotted = false)
    {
        g.setColour (gold());
        if (! dotted) { g.strokePath (p, juce::PathStrokeType (0.9f)); return; }
        juce::Path d;
        const float dash[2] = { 2.0f, 2.5f };
        juce::PathStrokeType (1.0f).createDashedStroke (d, p, dash, 2);
        g.fillPath (d);
    }
    juce::Path run (std::initializer_list<juce::Point<float>> pts)
    {
        juce::Path p;
        std::vector<juce::Point<float>> v (pts);
        p.startNewSubPath (v[0]);
        for (size_t i = 1; i < v.size(); ++i) p.lineTo (v[i]);
        return p.createPathWithRoundedCorners (4.0f);
    }
    void node (juce::Graphics& g, float x, float y)
    {
        g.setColour (panel());
        g.fillEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f);
        g.setColour (gold());
        g.drawEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f, 0.9f);
    }
    void dot (juce::Graphics& g, float x, float y, float r = 2.0f)
    {
        g.setColour (gold());
        g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
    }
    void arc (juce::Graphics& g, float x, float y, float r)
    {
        juce::Path a;
        a.addCentredArc (x, y, r, r, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (gold());
        g.strokePath (a, juce::PathStrokeType (0.9f));
        const float d = r * 0.70710678f, s = 1.8f * r / kRing;
        dot (g, x - d, y + d, s);
        dot (g, x + d, y + d, s);
    }
}

void IroxEditor::addAmount (const char* id, const char* word, float x, float y)
{
    amounts.push_back (std::make_unique<IroxAmount>());
    auto& s = *amounts.back();
    board.addAndMakeVisible (s);
    s.setComponentID (id);
    sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, id, s));
    const juce::String w (word);
    s.textFromValueFunction = [w] (double v) { return w + " " + juce::String ((int) std::lround (v * 100.0)); };
    s.updateText();
    s.setTooltip (w == "Mod" ? "How far the internal modulation moves this control" : "How far the Randomise button moves this control");
    s.setBounds (juce::roundToInt (x) - 42, juce::roundToInt (y), 84, 15);
}

void IroxEditor::addKnob (const juce::String& name, const char* id, float x, float y, const char* modId, const char* rndId, bool isType)
{
    // The name is written 45 units under the knob's centre, the value 59 (Type: 56 and 70, below its ring of names).
    knobs.push_back (std::make_unique<IroxKnob> (x, y, (int) (kRing * 2.0f), isType ? 91 : 79, 100));
    auto& k = *knobs.back();
    board.addAndMakeVisible (k);
    k.setComponentID (id);
    sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, id, k));
    if (isType)
        k.textFromValueFunction = [] (double v) { return juce::String (irox_params::modTypeNames()[juce::jlimit (0, 6, (int) std::lround (v * 6.0))]); };
    else
        k.textFromValueFunction = [] (double v) { return juce::String ((int) std::lround (v * 100.0)) + " %"; };
    k.setNumDecimalPlacesToDisplay (2);
    k.updateText();
    k.place();
    names.push_back ({ name.toUpperCase(), x, y + (isType ? 56.0f : 45.0f), 104.0f });
    if (modId != nullptr) addAmount (modId, "Mod", x, y + 68.0f);
    if (rndId != nullptr) addAmount (rndId, "Rnd", x, y + 86.0f);
}

IroxEditor::IroxEditor (IroxProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    board.setLookAndFeel (&lnf);

    // The fixed artwork, drawn once into a stored picture
    backdrop.setBounds (0, 0, baseWidth, baseHeight);
    backdrop.setInterceptsMouseClicks (false, false);
    backdrop.setBufferedToImage (true);
    board.addAndMakeVisible (backdrop);

    // Type's names go under its knob
    auto* typeParam = proc.apvts.getParameter ("mod_type");
    typeNames = std::make_unique<IroxTypeNames> (*typeParam, kSectionX[4], kTypeY);
    typeNames->setBounds (IroxTypeNames::areaFor (kSectionX[4], kTypeY));
    board.addAndMakeVisible (*typeNames);

    auto left = [] (int s) { return kSectionX[s] - kColumn; };
    auto right = [] (int s) { return kSectionX[s] + kColumn; };
    addKnob ("Level", "filter_level", left (0), kRow1, nullptr, nullptr);
    addKnob ("Cutoff", "filter_cutoff", left (0), kRow2, "filter_cutoff_mod", "filter_cutoff_rnd");
    addKnob ("Resonance", "filter_resonance", right (0), kRow2, "filter_resonance_mod", "filter_resonance_rnd");
    addKnob ("Level", "resonator_level", left (1), kRow1, nullptr, nullptr);
    addKnob ("Tune", "resonator_tune", right (1), kRow1, "resonator_tune_mod", "resonator_tune_rnd");
    addKnob ("Feedback", "resonator_feedback", left (1), kRow2, "resonator_feedback_mod", "resonator_feedback_rnd");
    addKnob ("Dissonance", "resonator_dissonance", right (1), kRow2, nullptr, nullptr);
    addKnob ("Level", "echo_level", left (2), kRow1, nullptr, nullptr);
    addKnob ("Repeats", "echo_repeats", right (2), kRow1, "echo_repeats_mod", "echo_repeats_rnd");
    addKnob ("Density", "echo_density", left (2), kRow2, "echo_density_mod", "echo_density_rnd");
    addKnob ("Filter", "echo_filter", right (2), kRow2, nullptr, nullptr);
    addKnob ("Level", "ambience_level", left (3), kRow1, nullptr, nullptr);
    addKnob ("Decay", "ambience_decay", right (3), kRow1, "ambience_decay_mod", "ambience_decay_rnd");
    addKnob ("Spacetime", "ambience_spacetime", left (3), kRow2, "ambience_spacetime_mod", "ambience_spacetime_rnd");
    addKnob ("Auto-pan", "ambience_autopan", right (3), kRow2, nullptr, nullptr);
    addKnob ("Level", "mod_level", left (4), kRow1, nullptr, "mod_level_rnd");
    addKnob ("Speed", "mod_speed", right (4), kRow1, nullptr, "mod_speed_rnd");
    addKnob ("Type", "mod_type", kSectionX[4], kTypeY, nullptr, nullptr, true);

    // Input and Output level: small knobs at the two ends of the signal path
    for (auto io : { std::pair<const char*, float> { "input_level", kInputX }, std::pair<const char*, float> { "output_level", kOutputX } })
    {
        knobs.push_back (std::make_unique<IroxKnob> (io.second, kPathY - 4.0f, (int) (kSmallRing * 2.0f), 61, 76));
        auto& k = *knobs.back();
        board.addAndMakeVisible (k);
        k.setComponentID (io.first);
        k.setTextValueSuffix (" dB");
        sliderAtts.push_back (std::make_unique<SliderAtt> (proc.apvts, io.first, k));
        k.updateText();
        k.place();
    }

    mode = std::make_unique<IroxChoice> (*proc.apvts.getParameter ("filter_mode"),
                                         juce::StringArray { "LOW PASS", "BAND PASS", "HIGH PASS", "COMB" }, IroxChoice::Kind::List);
    mode->setComponentID ("filter_mode");
    mode->setBounds (133, 206, 100, 84);
    board.addAndMakeVisible (*mode);
    position = std::make_unique<IroxChoice> (*proc.apvts.getParameter ("filter_position"),
                                             juce::StringArray { "1", "2", "3", "4" }, IroxChoice::Kind::Path);
    position->setComponentID ("filter_position");
    position->setBounds (IroxChoice::pathBounds());
    board.addAndMakeVisible (*position);

    randomise.setComponentID ("randomise");
    randomise.setTooltip ("Moves Cutoff, Resonance, Tune, Feedback, Repeats, Density, Decay, Spacetime, Modulation Level and Speed "
                          "by a random amount, up to their Rnd amount. Logic can automate it (parameter Randomise).");
    randomise.onClick = [this] { proc.randomise(); randomise.flash(); };
    randomise.setBounds ((int) kButtonX - 20, (int) kButtonY - 17, 160, 34);
    board.addAndMakeVisible (randomise);

    sizeBox.addItemList ({ "75 %", "100 %", "125 %", "150 %" }, 1);
    sizeBox.setSelectedId (2, juce::dontSendNotification);
    sizeBox.setComponentID ("window_size");
    sizeBox.onChange = [this]
    {
        static const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
        const float s = scales[juce::jlimit (0, 3, sizeBox.getSelectedId() - 1)];
        setSize (juce::roundToInt (baseWidth * s), juce::roundToInt (baseHeight * s));
    };
    sizeBox.setBounds (1058, 17, 100, 22);
    board.addAndMakeVisible (sizeBox);

    board.sendLookAndFeelChange();      // so every value text is made with this window's look
    tempo = tempoText (proc.lastHostBpm());
    board.onPaintOver = [this] (juce::Graphics& g) { paintLive (g); };
    addAndMakeVisible (board);
    board.setBounds (0, 0, baseWidth, baseHeight);
    setResizable (true, true);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 3 / 2, baseHeight * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / baseHeight);
    setSize (baseWidth, baseHeight);
    startTimerHz (30);
}

IroxEditor::~IroxEditor()
{
    stopTimer();
    board.setLookAndFeel (nullptr);
}

void IroxEditor::resized()
{
    board.setTransform (juce::AffineTransform::scale ((float) getWidth() / baseWidth, (float) getHeight() / baseHeight));
}

juce::String IroxEditor::tempoText (double bpm)
{
    return bpm > 0.0 ? "Tempo from Logic: " + juce::String (bpm, 1) + " BPM" : juce::String ("No host tempo: internal clock (60 BPM)");
}

juce::Array<juce::Rectangle<int>> IroxEditor::liveAreas()
{
    juce::Array<juce::Rectangle<int>> a;
    a.add (IroxChoice::pathBounds());                                            // the filter's place on the signal path
    a.add ({ (int) kTempoX - 2, (int) kTempoY - 15, (int) kTempoRoom, 20 });     // the tempo line
    a.add ({ (int) kButtonX - 20, (int) kButtonY - 17, 160, 34 });               // the Randomise button's light
    return a;
}

void IroxEditor::timerCallback()
{
    // Only what has changed is redrawn. The knobs, bars, lists, names and the button redraw themselves; the tempo line
    // is the one thing to look after here. With nothing changing, nothing is drawn.
    randomise.tick();
    const auto now = tempoText (proc.lastHostBpm());
    if (now != tempo)
    {
        tempo = now;
        board.repaint (liveAreas()[1]);
    }
}

void IroxEditor::paintLive (juce::Graphics& g)
{
    textIn (g, tempo, font (12.0f, false, 0.5f), kTempoX, kTempoY, text(), juce::Justification::centredLeft);
}

// ------------------------------------------------------------------------------------------------ fixed artwork

void IroxEditor::label (juce::Graphics& g, const juce::String& s, const juce::Font& f, float x, float y, juce::Colour c,
                        float room, juce::Justification just)
{
    textIn (g, s, f, x, y, c, just);
    for (auto& e : fits) if (e.text == s && juce::approximatelyEqual (e.room, room)) return;
    fits.push_back ({ s, widthOf (s, f), room });
}

void IroxEditor::paintBackdrop (juce::Graphics& g)
{
    const auto caps = font (11.0f, false, 1.6f);
    const auto heading = font (11.0f, false, 2.0f);
    g.fillAll (panel());

    // Header
    label (g, "PARTICLEDOTS", font (11.0f, false, 2.5f), 22.0f, 32.0f, muted(), 124.0f, juce::Justification::centredLeft);
    label (g, "v" + IroxProcessor::versionString(), font (11.0f, false, 1.0f), 156.0f, 32.0f, muted(), 80.0f, juce::Justification::centredLeft);
    label (g, "IRO-X", titleFont(), 590.0f, titleBaseline, goldText(), titleRight - titleLeft);
    g.setColour (gold());
    g.fillRect (380.0f, 28.6f, ornamentLeftEnd - 380.0f, 0.8f);
    g.fillRect (ornamentRightStart, 28.6f, 800.0f - ornamentRightStart, 0.8f);
    dot (g, 380.0f, 29.0f, 1.8f);
    dot (g, 800.0f, 29.0f, 1.8f);
    label (g, "WINDOW SIZE", font (11.0f, false, 1.5f), 1046.0f, 32.0f, goldText(), 140.0f, juce::Justification::centredRight);

    // Section frames, each with its title set into the top line
    auto frame = [&] (float x, float y, float w, float h, const char* title)
    {
        g.setColour (gold());
        g.drawRoundedRectangle (x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 10.0f, 0.9f);
        const auto t = juce::String::fromUTF8 (title);
        const float tw = widthOf (t, heading);
        g.setColour (panel());
        g.fillRect (x + w * 0.5f - tw * 0.5f - 6.0f, y - 5.0f, tw + 12.0f, 11.0f);
        label (g, t, heading, x + w * 0.5f, y + 4.5f, goldText(), w - 36.0f);
    };
    frame (14.0f, 58.0f, 1152.0f, 96.0f, "SIGNAL PATH  \xc2\xb7  FILTER POSITION IN CHAIN");

    // The signal path: Input, Resonator, Echo, Ambience, Output (the filter's place is a control)
    g.setColour (gold());
    g.fillRect (kInputX + kSmallRing, kPathY - 0.45f, kOutputX - kInputX - 2.0f * kSmallRing, 0.9f);
    for (float x : { 150.0f, 1030.0f })
    {
        juce::Path a;
        a.addTriangle (x - 4.0f, kPathY - 4.0f, x + 3.0f, kPathY, x - 4.0f, kPathY + 4.0f);
        g.setColour (gold());
        g.fillPath (a);
    }
    const char* boxes[3] = { "RESONATOR", "ECHO", "AMBIENCE" };
    for (int i = 0; i < 3; ++i)
    {
        const float x = kSectionX[i + 1];
        const juce::Rectangle<float> r (x - 54.0f, kPathY - 13.0f, 108.0f, 26.0f);
        g.setColour (panel());
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (gold());
        g.drawRoundedRectangle (r, 5.0f, 0.9f);
        label (g, boxes[i], caps, x, kPathY + 4.0f, text(), 100.0f);
    }
    for (auto io : { std::pair<const char*, float> { "INPUT", kInputX }, std::pair<const char*, float> { "OUTPUT", kOutputX } })
    {
        arc (g, io.second, kPathY - 4.0f, kSmallRing);
        label (g, io.first, font (10.0f, false, 1.0f), io.second, kPathY + 31.0f, text(), 76.0f);
    }

    const char* titles[5] = { "FILTER + VCA", "RESONATOR", "ECHO", "AMBIENCE", "MODULATION" };
    for (int i = 0; i < 5; ++i) frame (kSectionX[i] - 112.0f, 170.0f, 224.0f, 324.0f, titles[i]);

    // Knob arcs and names
    for (const auto& k : knobs)
        if (k->ring == (int) (kRing * 2.0f)) arc (g, k->cx, k->cy, kRing);
    for (const auto& n : names) label (g, n.text, caps, n.x, n.y, text(), n.room);
    label (g, "MODE", font (11.0f, false, 1.5f), kSectionX[0] + kColumn, 198.0f, goldText(), 100.0f);

    // Flow lines. Solid: Modulation reaches the four effect sections (by each Mod amount). Dotted: Randomise reaches
    // all five sections (by each Rnd amount). Where the dotted risers cross the solid line, the solid line hops.
    const float mx0 = kSectionX[0] - kRiser, mx4 = kSectionX[4] - kRiser;
    stroke (g, run ({ { mx4, kSectionBottom }, { mx4, kModY }, { mx0, kModY }, { mx0, kSectionBottom } }));
    for (int i = 1; i < 4; ++i)
    {
        stroke (g, run ({ { kSectionX[i] - kRiser, kModY }, { kSectionX[i] - kRiser, kSectionBottom } }));
        dot (g, kSectionX[i] - kRiser, kModY);
    }
    stroke (g, run ({ { kButtonX, kButtonY - IroxRoundButton::radius }, { kButtonX, kRndY }, { kSectionX[4] + kRiser, kRndY },
                      { kSectionX[4] + kRiser, kSectionBottom } }), true);
    for (int i = 0; i < 4; ++i)
    {
        const float x = kSectionX[i] + kRiser;
        g.setColour (panel());
        g.fillRect (x - 6.0f, kModY - 2.0f, 12.0f, 4.0f);
        juce::Path hop;
        hop.startNewSubPath (x - 8.0f, kModY);
        hop.lineTo (x - 6.0f, kModY);
        hop.quadraticTo (x, kModY - 9.0f, x + 6.0f, kModY);
        hop.lineTo (x + 8.0f, kModY);
        stroke (g, hop);
        stroke (g, run ({ { x, kRndY }, { x, kSectionBottom } }), true);
        dot (g, x, kRndY);
    }
    for (int i = 0; i < 5; ++i)
    {
        node (g, kSectionX[i] - kRiser, kSectionBottom);
        node (g, kSectionX[i] + kRiser, kSectionBottom);
    }

    // Bottom frame: Randomise, tempo, and the key to the two lines
    frame (14.0f, 540.0f, 1152.0f, 48.0f, "RANDOMISE  \xc2\xb7  TEMPO");
    label (g, "sets the echo time, modulation speed and auto-pan", font (10.5f, false, 0.3f), kTempoX, 578.0f, muted(), kTempoRoom,
           juce::Justification::centredLeft);
    stroke (g, run ({ { 770.0f, 559.0f }, { 806.0f, 559.0f } }));
    stroke (g, run ({ { 770.0f, 576.0f }, { 806.0f, 576.0f } }), true);
    const auto key = font (10.0f, false, 1.0f);
    label (g, "MODULATION, BY EACH MOD AMOUNT", key, 818.0f, 563.0f, soft(), 340.0f, juce::Justification::centredLeft);
    label (g, "RANDOMISE, BY EACH RND AMOUNT", key, 818.0f, 580.0f, soft(), 340.0f, juce::Justification::centredLeft);

    // Notice
    const auto small = font (10.5f);
    label (g, "Unofficial plugin, not made, approved or supported by Befaco or by Mutable Instruments. Based on the open-source Befaco Iroi",
           small, 590.0f, 605.0f, muted(), 1150.0f);
    label (g, "firmware (GPL-3.0), which contains code adapted from Mutable Instruments (MIT). Do not contact Befaco about this plugin.",
           small, 590.0f, 619.0f, muted(), 1150.0f);
}
