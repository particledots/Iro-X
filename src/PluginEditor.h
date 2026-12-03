#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Controls.h"
#include <memory>
#include <vector>

// The window in the "gold sections" look: the signal path (Input, the filter's place in the chain, Output), five framed
// sections with a knob per control and its Mod and Rnd amounts, flow lines for Modulation and Randomise, the Randomise
// button, the tempo Logic gives the plugin, and the window size.
//
// Drawing is split in two so the window stays light: the fixed artwork is drawn once into a stored picture (again only
// when the window opens or changes size); 30 times a second only what can have changed is redrawn.
class IroxEditor : public juce::AudioProcessorEditor,
                   private juce::Timer
{
public:
    explicit IroxEditor (IroxProcessor&);
    ~IroxEditor() override;
    void resized() override;

    static constexpr int baseWidth = IroxStyle::panelW, baseHeight = IroxStyle::panelH;

    // ---- for the plugin test ----
    // A text of the fixed artwork with the room it has.
    struct Fit { juce::String text; float width, room; };
    const std::vector<Fit>& textFits() const { return fits; }
    juce::Component& getBoard() { return board; }
    juce::Component& getBackdrop() { return backdrop; }
    // The areas redrawn 30 times a second, in panel units.
    static juce::Array<juce::Rectangle<int>> liveAreas();
    static juce::String tempoText (double bpm);

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;

    struct Backdrop : juce::Component
    {
        explicit Backdrop (IroxEditor& e) : owner (e) {}
        void paint (juce::Graphics& g) override { owner.paintBackdrop (g); }
        IroxEditor& owner;
    };
    // The whole window content sits on a fixed 1180 x 628 board that is scaled to the window size.
    struct Board : juce::Component
    {
        std::function<void (juce::Graphics&)> onPaintOver;
        void paintOverChildren (juce::Graphics& g) override { if (onPaintOver) onPaintOver (g); }
    };
    // What the fixed artwork writes about each knob
    struct Name { juce::String text; float x, y, room; };

    void addKnob (const juce::String& name, const char* id, float x, float y, const char* modId, const char* rndId, bool isType = false);
    void addAmount (const char* id, const char* label, float x, float y);
    void paintBackdrop (juce::Graphics&);
    void paintLive (juce::Graphics&);
    void label (juce::Graphics&, const juce::String&, const juce::Font&, float x, float y, juce::Colour, float room,
                juce::Justification = juce::Justification::centred);
    void timerCallback() override;

    IroxProcessor& proc;
    IroxLookAndFeel lnf;
    Board board;
    Backdrop backdrop { *this };
    std::vector<std::unique_ptr<IroxKnob>> knobs;
    std::vector<std::unique_ptr<IroxAmount>> amounts;
    std::unique_ptr<IroxChoice> mode, position;
    std::unique_ptr<IroxTypeNames> typeNames;
    IroxRoundButton randomise { "Randomise" };
    juce::ComboBox sizeBox;
    std::vector<Name> names;
    std::vector<Fit> fits;
    juce::String tempo;
    // declared last so they are destroyed first, before the controls they are attached to
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IroxEditor)
};
