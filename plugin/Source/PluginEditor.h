// The Strange Drift window in the "gold sections" look (approved 2026-11-26): Speed (with Hold and New start) and Blend on
// the left; the three circuit frames (ripple, tide, glacier), each with glowing X, Y, Z lights and level bars, Lean,
// Nudge and Nudge from on ripple and tide; MIDI out channel and Lights | Orbits at the bottom; two gold flow lines.
// The panel is drawn at its design size (780 x 500) and the editor scales it (80% to 200%), as on Ogdoad.
//
// Drawing is split in two so the panel stays light to draw:
//   - the fixed artwork (frames, titles, labels, knob arcs, flow lines) is a child component drawn once into a stored
//     picture (again only when the window opens or is resized);
//   - 30 times a second only the parts that moved (lights, bars, orbit traces, trip times) are drawn again.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include "PluginProcessor.h"
#include "Style.h"

class DriftLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DriftLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override {}      // drawn with the background
    juce::Font getComboBoxFont (juce::ComboBox&) override { return DriftStyle::font (11.0f, false, 0.5f); }
    juce::Font getPopupMenuFont() override { return DriftStyle::font (13.0f); }
    juce::Font getSliderPopupFont (juce::Slider&) override { return DriftStyle::font (13.0f); }
    juce::Font getLabelFont (juce::Label&) override { return DriftStyle::font (11.0f, false, 1.0f); }
};

// Everything that moves: the lights and bars (or the Orbits traces), the trip times, the Speed read-out and the
// blend lights. Drawn over the stored picture, under the controls, and never takes mouse clicks.
class LightsLayer : public juce::Component, private juce::Timer
{
public:
    explicit LightsLayer (DriftProcessor& p);
    ~LightsLayer() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void setOrbits (bool shouldShowOrbits) { if (orbits != shouldShowOrbits) { orbits = shouldShowOrbits; repaint(); } }
    bool isOrbits() const { return orbits; }

private:
    void timerCallback() override;
    void paintLights (juce::Graphics&, int card);
    void paintOrbit (juce::Graphics&, int card);
    DriftProcessor& proc;
    bool orbits = false;
    std::array<std::array<float, strangedrift::Engine::kTracePoints * 2>, strangedrift::kNumCircuits> traces {};
    std::array<int, strangedrift::kNumCircuits> traceCounts {};

    // What was last drawn, so only the parts that moved are drawn again.
    std::array<int, strangedrift::kNumOutputs> drawnLevel {};
    std::array<float, strangedrift::kNumCircuits> drawnTraceEnd {};
    float drawnSpeed = -1.0f;
    bool drawnHeld = false, drawnOrbits = false, firstFrame = true;
public:
    static juce::Rectangle<int> cardArea (int card) { return { (int) DriftStyle::cardX[card] + 4, 76, (int) DriftStyle::cardW - 8, 238 }; }
    static juce::Rectangle<int> blendArea()         { return { 20, 334, 122, 76 }; }
    static juce::Rectangle<int> speedArea()         { return { 20, 168, 122, 16 }; }
    // One column of lights (Lights view): labels, light, bar and CC label. Y's column also covers Z.
    static juce::Rectangle<int> columnArea (int card, int col, int cols) { return { (int) DriftStyle::columnX (card, col) - 31, 104, 62 * cols, 204 }; }
    // Every area that can be drawn again (panel units), for the drawing-cost check.
    static juce::Array<juce::Rectangle<int>> liveAreas();
    int framesDrawn = 0;
    double areaDrawn = 0.0;                  // for the offline checks: total area drawn again, in panel pixels
};

// The whole panel at its design size (780 x 500). The editor below scales it to the window.
class DriftPanel : public juce::Component, private juce::ValueTree::Listener
{
public:
    explicit DriftPanel (DriftProcessor&);
    ~DriftPanel() override;

    void resized() override;

    // For the offline checks: every control and the parameter it moves.
    struct ControlInfo { juce::Component* control; juce::String paramId; };
    std::vector<ControlInfo> controls();
    // For the offline checks: the fixed artwork layer.
    juce::Component& getBackdrop() { return backdrop; }

    // Lights | Orbits: what the three circuit frames show. Saved with the project (not an audio parameter).
    juce::TextButton lightsButton { "Lights" }, orbitsButton { "Orbits" };
    juce::TextButton newStartButton { "New start" };
    bool isOrbitsView() const { return lights.isOrbits(); }
    const LightsLayer& lightsLayer() const { return lights; }
    static inline const juce::Identifier orbitsViewProperty { "orbitsView" };

    static constexpr int kWidth = DriftStyle::panelW, kHeight = DriftStyle::panelH;     // the design size

private:
    struct Backdrop : public juce::Component
    {
        explicit Backdrop (DriftPanel& p) : owner (p) {}
        void paint (juce::Graphics& g) override { owner.paintBackdrop (g); }
        DriftPanel& owner;
    };

    void paintBackdrop (juce::Graphics&);
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override;
    void valueTreeRedirected (juce::ValueTree&) override;
    void showView (bool orbits);

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    DriftProcessor& proc;
    DriftLookAndFeel lnf;
    Backdrop backdrop { *this };
    LightsLayer lights;

    juce::Slider speedKnob;
    std::array<juce::Slider, 2> leanKnobs, nudgeKnobs;
    std::array<juce::ComboBox, 2> nudgeFromBoxes;
    juce::ComboBox channelBox;
    juce::TextButton holdButton { "Hold" };

    std::unique_ptr<SliderAttachment> speedAtt;
    std::array<std::unique_ptr<SliderAttachment>, 2> leanAtt, nudgeAtt;
    std::array<std::unique_ptr<ComboAttachment>, 2> nudgeFromAtt;
    std::unique_ptr<ComboAttachment> channelAtt;
    std::unique_ptr<ButtonAttachment> holdAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DriftPanel)
};

// The plugin window: resizable between 80% and 200% of the design size, proportions locked. The panel is drawn at its
// design size and scaled to fit, so every control, light and letter grows together. The width is saved with the project.
class DriftEditor : public juce::AudioProcessorEditor
{
public:
    explicit DriftEditor (DriftProcessor&);
    ~DriftEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // For the offline checks (they forward to the panel).
    std::vector<DriftPanel::ControlInfo> controls() { return panel.controls(); }
    bool isOrbitsView() const { return panel.isOrbitsView(); }

    static constexpr int kWidth = DriftPanel::kWidth, kHeight = DriftPanel::kHeight;
    static constexpr int kMinWidth = 624, kMaxWidth = 1560;     // 80% and 200%
    static inline const juce::Identifier widthProperty { "editorWidth" };
    static int heightForWidth (int width) { return juce::roundToInt ((double) width * kHeight / kWidth); }

    DriftPanel panel;

private:
    DriftProcessor& proc;
    juce::ComponentBoundsConstrainer constrainer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DriftEditor)
};
