#include "PluginEditor.h"
#include "Parameters.h"
#include <DriftFontData.h>

#include <cmath>

using namespace DriftStyle;

// ------------------------------------------------------------------------------------------------ fonts

namespace
{
    juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
    struct Faces
    {
        juce::Typeface::Ptr regular = load (DriftFontData::SpaceGroteskRegular_ttf, DriftFontData::SpaceGroteskRegular_ttfSize);
        juce::Typeface::Ptr medium  = load (DriftFontData::SpaceGroteskMedium_ttf, DriftFontData::SpaceGroteskMedium_ttfSize);
        juce::Typeface::Ptr title   = load (DriftFontData::MarcellusRegular_ttf, DriftFontData::MarcellusRegular_ttfSize);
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

    const juce::Font& capsFont() { static const juce::Font f = font (11.0f, false, 2.0f); return f; }

    // A path with softly rounded corners through the given points.
    juce::Path run (std::initializer_list<juce::Point<float>> pts)
    {
        juce::Path p;
        std::vector<juce::Point<float>> v (pts);
        p.startNewSubPath (v[0]);
        for (size_t i = 1; i < v.size(); ++i) p.lineTo (v[i]);
        return p.createPathWithRoundedCorners (4.0f);
    }
    void stroke (juce::Graphics& g, const juce::Path& p, float w = 0.9f)
    {
        g.setColour (gold());
        g.strokePath (p, juce::PathStrokeType (w));
    }
    void node (juce::Graphics& g, float x, float y)
    {
        g.setColour (panel());
        g.fillEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f);
        g.setColour (gold());
        g.drawEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f, 0.9f);
    }
    void junction (juce::Graphics& g, float x, float y)
    {
        g.setColour (gold());
        g.fillEllipse (x - 2.0f, y - 2.0f, 4.0f, 4.0f);
    }

    juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

    const char* kCardNames[3] = { "RIPPLE", "TIDE", "GLACIER" };

    // A level bar: rises above its centre line (blue) or falls below it (cream).
    void drawBar (juce::Graphics& g, float cx, float top, float h, double v)
    {
        const juce::Rectangle<float> bar (cx - 6.0f, top, 12.0f, h);
        g.setColour (skirt());
        g.fillRoundedRectangle (bar, 6.0f);
        g.setColour (skirtLine());
        g.drawRoundedRectangle (bar.reduced (0.4f), 6.0f, 0.8f);
        const float mid = top + h * 0.5f;
        const float hgt = h * 0.5f * (float) juce::jlimit (0.0, 1.0, std::fabs (v));
        if (hgt > 0.3f)
        {
            g.setColour (lightColour (v).withAlpha (0.85f));
            g.fillRoundedRectangle (v >= 0.0 ? juce::Rectangle<float> (cx - 6.0f, mid - hgt, 12.0f, hgt)
                                             : juce::Rectangle<float> (cx - 6.0f, mid, 12.0f, hgt), juce::jmin (3.0f, hgt * 0.5f));
        }
        g.setColour (gold().withAlpha (0.6f));
        g.fillRect (cx - 10.0f, mid - 0.4f, 20.0f, 0.8f);
    }
}

juce::Font DriftStyle::font (float size, bool medium, float spacing)
{
    return make (medium ? faces().medium : faces().regular, size, spacing);
}

juce::Font DriftStyle::titleFont()
{
    return make (faces().title, titleSize, 8.0f);
}

// ================================================================================================ look

DriftLookAndFeel::DriftLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, menu());
    setColour (juce::PopupMenu::textColourId, text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, lampFill());
    setColour (juce::PopupMenu::highlightedTextColourId, text());
    setColour (juce::ComboBox::textColourId, text());
    setColour (juce::ComboBox::backgroundColourId, panel());
    setColour (juce::ComboBox::outlineColourId, gold());
    setColour (juce::ComboBox::arrowColourId, gold());
    setColour (juce::BubbleComponent::backgroundColourId, menu());
    setColour (juce::BubbleComponent::outlineColourId, gold());
    setColour (juce::TooltipWindow::textColourId, text());
    setColour (juce::Label::textColourId, text());
}

void DriftLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float u = juce::jmin (r.getWidth(), r.getHeight()) / 62.0f;     // one panel unit of the big knob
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

void DriftLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (gold());
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 0.8f);
    juce::Path chevron;
    const float cx = (float) w - 13.0f, cy = (float) h * 0.5f;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.5f);
    chevron.lineTo (cx, cy + 2.5f);
    chevron.lineTo (cx + 4.0f, cy - 2.5f);
    g.strokePath (chevron, juce::PathStrokeType (0.9f));
}

void DriftLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBorderSize (juce::BorderSize<int> (0));
    label.setBounds (0, 0, box.getWidth() - 14, box.getHeight());
    label.setJustificationType (juce::Justification::centred);
    label.setFont (font (11.0f, false, 0.5f));
}

// The Hold button is a round lamp button with its label; the others are gold pills lit blue while on or pressed.
void DriftLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool, bool down)
{
    const auto bounds = b.getLocalBounds().toFloat();
    const bool lit = b.getToggleState() || down;
    const auto label = b.getButtonText().toUpperCase();
    if (b.getComponentID() == "hold")
    {
        const float cx = bounds.getX() + 20.0f, cy = bounds.getCentreY(), rr = 13.0f;
        if (lit)
        {
            g.setColour (lamp().withAlpha (0.18f));
            g.fillEllipse (cx - 19.0f, cy - 19.0f, 38.0f, 38.0f);
            g.setColour (lampFill());
            g.fillEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f);
            g.setColour (lamp());
            g.drawEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, 1.4f);
        }
        else
        {
            g.setColour (skirt());
            g.fillEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f);
            g.setColour (gold());
            g.drawEllipse (cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, 1.1f);
        }
        textIn (g, label, font (11.0f, false, 1.6f), cx + rr + 9.0f, cy + 4.0f, text(), juce::Justification::centredLeft);
        return;
    }
    const auto r = bounds.reduced (0.5f);
    if (lit)
    {
        g.setColour (lampFill());
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    }
    g.setColour (lit ? lamp() : gold());
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, lit ? 1.1f : 0.7f);
    textIn (g, label, font (11.0f, false, 1.2f), r.getCentreX(), r.getCentreY() + 4.0f, text(), juce::Justification::centred);
}

// ================================================================================================
LightsLayer::LightsLayer (DriftProcessor& p) : proc (p)
{
    setInterceptsMouseClicks (false, false);
    setOpaque (false);
    proc.copyTraces (traces, traceCounts);
    startTimerHz (30);
}

juce::Array<juce::Rectangle<int>> LightsLayer::liveAreas()
{
    juce::Array<juce::Rectangle<int>> a;
    for (int c = 0; c < strangedrift::kNumCircuits; ++c) a.add (cardArea (c));
    a.add (blendArea());
    a.add (speedArea());
    return a;
}

void LightsLayer::timerCallback()
{
    if (orbits) proc.copyTraces (traces, traceCounts);

    // Only what has visibly moved is drawn again: a light whose level moved by more than 1/150 of its range (less
    // than half a pixel of its bar), a card whose trace moved on, the read-outs when Speed or Hold changed.
    const float speed = proc.speedNow.load();
    const bool held = proc.held.load();
    const bool all = firstFrame || speed != drawnSpeed || held != drawnHeld || orbits != drawnOrbits;
    std::array<int, strangedrift::kNumOutputs> level {};
    for (int i = 0; i < strangedrift::kNumOutputs; ++i)
        level[(size_t) i] = juce::roundToInt (proc.outputs[(size_t) i].load() * 150.0f);

    auto draw = [this] (juce::Rectangle<int> r) { repaint (r); areaDrawn += (double) r.getWidth() * r.getHeight(); };
    for (int c = 0; c < strangedrift::kNumCircuits; ++c)
    {
        const bool xMoved = level[(size_t) (c * 2)] != drawnLevel[(size_t) (c * 2)];
        const bool yMoved = level[(size_t) (c * 2 + 1)] != drawnLevel[(size_t) (c * 2 + 1)];
        const float traceEnd = traceCounts[(size_t) c] > 0
            ? traces[(size_t) c][(size_t) ((traceCounts[(size_t) c] - 1) * 2)] + 3.0f * traces[(size_t) c][(size_t) ((traceCounts[(size_t) c] - 1) * 2 + 1)] : 0.0f;
        if (all)
            draw (cardArea (c));
        else if (orbits)
        {
            if (xMoved || yMoved || traceEnd != drawnTraceEnd[(size_t) c]) draw (cardArea (c));
        }
        else
        {
            if (xMoved) draw (columnArea (c, 0, 1));
            if (yMoved) draw (columnArea (c, 1, 2));
        }
        drawnTraceEnd[(size_t) c] = traceEnd;
    }
    if (all || level[strangedrift::kOutBlend] != drawnLevel[strangedrift::kOutBlend]) draw (blendArea());
    if (all) draw (speedArea());

    drawnLevel = level;
    drawnSpeed = speed;
    drawnHeld = held;
    drawnOrbits = orbits;
    firstFrame = false;
    ++framesDrawn;
}

void LightsLayer::paintLights (juce::Graphics& g, int card)
{
    const char* labels[3] = { "X", "Y", "Z" };
    const double x = proc.outputs[(size_t) (card * 2)].load(), y = proc.outputs[(size_t) (card * 2 + 1)].load();
    const double values[3] = { x, y, -y };
    for (int col = 0; col < 3; ++col)
    {
        const float cx = columnX (card, col);
        const double v = values[col];
        textAt (g, labels[col], cx, labelY, text(), 11.0f, juce::Justification::centred, 2.0f);
        drawLight (g, cx, lightY, 11.0f, lightColour (v), std::fabs (v));
        drawBar (g, cx, barTop, barH, v);
        const juce::String sub = col < 2 ? "CC " + juce::String (strangedrift::coarseCc (card * 2 + col)) : juce::String ("Y FLIPPED");
        textAt (g, sub, cx, ccY, muted(), 11.0f, juce::Justification::centred, 1.0f);
    }
}

void LightsLayer::paintOrbit (juce::Graphics& g, int card)
{
    const juce::Rectangle<float> box (cardX[card] + 14.0f, 100.0f, cardW - 28.0f, 192.0f);
    g.setColour (panel());
    g.fillRoundedRectangle (box, 6.0f);
    g.setColour (gold().withAlpha (0.6f));
    g.drawRoundedRectangle (box.reduced (0.3f), 6.0f, 0.6f);
    g.setColour (gold().withAlpha (0.35f));
    g.fillRect (box.getCentreX() - 0.3f, box.getY() + 6.0f, 0.6f, box.getHeight() - 12.0f);
    g.fillRect (box.getX() + 6.0f, box.getCentreY() - 0.3f, box.getWidth() - 12.0f, 0.6f);

    auto px = [&] (float vx) { return box.getX() + 8.0f + (box.getWidth() - 16.0f) * 0.5f * (vx + 1.0f); };
    auto py = [&] (float vy) { return box.getBottom() - 8.0f - (box.getHeight() - 16.0f) * 0.5f * (vy + 1.0f); };

    const int n = traceCounts[(size_t) card];
    const auto& t = traces[(size_t) card];
    const int chunks = 8;
    for (int ch = 0; ch < chunks && n > 1; ++ch)
    {
        const int a = n * ch / chunks, b = juce::jmin (n - 1, n * (ch + 1) / chunks);
        if (b <= a) continue;
        juce::Path p;
        p.startNewSubPath (px (t[(size_t) (a * 2)]), py (t[(size_t) (a * 2 + 1)]));
        for (int k = a + 1; k <= b; ++k) p.lineTo (px (t[(size_t) (k * 2)]), py (t[(size_t) (k * 2 + 1)]));
        g.setColour (text().withAlpha (0.10f + 0.70f * (float) (ch + 1) / (float) chunks));
        g.strokePath (p, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float vx = proc.outputs[(size_t) (card * 2)].load(), vy = proc.outputs[(size_t) (card * 2 + 1)].load();
    drawLamp (g, px (vx), py (vy), true, 3.6f);

    textAt (g, utf8 ("X ACROSS \xc2\xb7 Y UP"), cardX[card] + cardW * 0.5f, 308.0f, muted(), 11.0f, juce::Justification::centred, 1.0f);
}

void LightsLayer::paint (juce::Graphics& g)
{
    const auto clip = g.getClipBounds();
    const bool held = proc.held.load();
    const double speed = proc.speedNow.load();

    // Speed read-out.
    if (clip.intersects (speedArea()))
        textAt (g, std::fabs (speed - 1.0) < 0.005 ? utf8 ("1\xc3\x97 (as the module)") : DriftParams::speedFactorText (speed),
                speedX, speedY + 67.0f, muted(), 11.0f);

    for (int card = 0; card < 3; ++card)
    {
        if (! clip.intersects (cardArea (card))) continue;
        // The trip time at this speed.
        const juce::String trip = held ? juce::String ("held") : utf8 ("\xe2\x89\x88 ") + DriftParams::durationText (strangedrift::kTripSeconds[card] / speed);
        textAt (g, trip, cardX[card] + cardW - 14.0f, tripY, text(), 11.0f, juce::Justification::centredRight);

        if (orbits) paintOrbit (g, card);
        else paintLights (g, card);
    }

    // Blend + and blend -.
    if (clip.intersects (blendArea()))
    {
        const double b = proc.outputs[strangedrift::kOutBlend].load();
        const double plus = juce::jmax (0.0, b), minus = juce::jmax (0.0, -b);
        drawLight (g, blendX[0], blendLightY, 11.0f, lamp(), plus);
        drawLight (g, blendX[1], blendLightY, 11.0f, text(), minus);
        for (int k = 0; k < 2; ++k)
        {
            const double v = k == 0 ? plus : minus;
            const juce::Rectangle<float> bar (blendX[k] - 6.0f, blendBarTop, 12.0f, blendBarH);
            g.setColour (skirt());
            g.fillRoundedRectangle (bar, 6.0f);
            g.setColour (skirtLine());
            g.drawRoundedRectangle (bar.reduced (0.4f), 6.0f, 0.8f);
            const float hgt = blendBarH * (float) juce::jlimit (0.0, 1.0, v);
            if (hgt > 0.3f)
            {
                g.setColour ((k == 0 ? lamp() : text()).withAlpha (0.85f));
                g.fillRoundedRectangle (k == 0 ? juce::Rectangle<float> (blendX[k] - 6.0f, blendBarTop + blendBarH - hgt, 12.0f, hgt)
                                               : juce::Rectangle<float> (blendX[k] - 6.0f, blendBarTop, 12.0f, hgt), juce::jmin (6.0f, hgt * 0.5f));
            }
        }
    }
}

// ================================================================================================
DriftPanel::DriftPanel (DriftProcessor& p)
    : proc (p), lights (p)
{
    setLookAndFeel (&lnf);
    auto& vts = proc.getValueTreeState();

    backdrop.setBounds (0, 0, kWidth, kHeight);
    backdrop.setInterceptsMouseClicks (false, false);
    backdrop.setBufferedToImage (true);
    addAndMakeVisible (backdrop);
    addAndMakeVisible (lights);                    // before the controls, so they sit on top of it

    auto setupKnob = [this] (juce::Slider& k, const juce::String& name, double home)
    {
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.setRotaryParameters (juce::MathConstants<float>::pi * -0.75f, juce::MathConstants<float>::pi * 0.75f, true);
        k.setPopupDisplayEnabled (true, true, this);
        k.setName (name);
        k.setDoubleClickReturnValue (true, home);
        addAndMakeVisible (k);
    };
    setupKnob (speedKnob, "speed", 0.5);
    speedAtt = std::make_unique<SliderAttachment> (vts, DriftParams::speed, speedKnob);

    for (int c = 0; c < 2; ++c)
    {
        setupKnob (leanKnobs[(size_t) c], "lean", 0.0);
        setupKnob (nudgeKnobs[(size_t) c], "nudge", 0.0);
        leanAtt[(size_t) c]  = std::make_unique<SliderAttachment> (vts, DriftParams::lean[c], leanKnobs[(size_t) c]);
        nudgeAtt[(size_t) c] = std::make_unique<SliderAttachment> (vts, DriftParams::nudge[c], nudgeKnobs[(size_t) c]);

        auto& box = nudgeFromBoxes[(size_t) c];
        const auto& names = DriftParams::nudgeFromNames[c];
        for (int k = 0; k < names.size(); ++k)
            box.addItem ("Nudge from: " + names[k].substring (0, 1).toLowerCase() + names[k].substring (1), k + 1);
        addAndMakeVisible (box);
        nudgeFromAtt[(size_t) c] = std::make_unique<ComboAttachment> (vts, DriftParams::nudgeFrom[c], box);
    }

    for (int ch = 1; ch <= 16; ++ch) channelBox.addItem (juce::String (ch), ch);
    addAndMakeVisible (channelBox);
    channelAtt = std::make_unique<ComboAttachment> (vts, DriftParams::outChannel, channelBox);

    holdButton.setComponentID ("hold");
    holdButton.setClickingTogglesState (true);
    addAndMakeVisible (holdButton);
    holdAtt = std::make_unique<ButtonAttachment> (vts, DriftParams::hold, holdButton);

    newStartButton.setTooltip ("Jump to a fresh, random place on all three circuits");
    newStartButton.onClick = [this] { proc.requestNewStart(); };
    addAndMakeVisible (newStartButton);

    // Lights | Orbits: one or the other; the choice is kept in the saved state.
    lightsButton.setRadioGroupId (4712);
    orbitsButton.setRadioGroupId (4712);
    lightsButton.setClickingTogglesState (true);
    orbitsButton.setClickingTogglesState (true);
    lightsButton.onClick = [this] { if (lightsButton.getToggleState()) proc.getValueTreeState().state.setProperty (orbitsViewProperty, false, nullptr); };
    orbitsButton.onClick = [this] { if (orbitsButton.getToggleState()) proc.getValueTreeState().state.setProperty (orbitsViewProperty, true, nullptr); };
    addAndMakeVisible (lightsButton);
    addAndMakeVisible (orbitsButton);
    showView ((bool) vts.state.getProperty (orbitsViewProperty, false));
    vts.state.addListener (this);

    setSize (kWidth, kHeight);
}

DriftPanel::~DriftPanel()
{
    proc.getValueTreeState().state.removeListener (this);
    setLookAndFeel (nullptr);
}

void DriftPanel::showView (bool orbits)
{
    lights.setOrbits (orbits);
    lightsButton.setToggleState (! orbits, juce::dontSendNotification);
    orbitsButton.setToggleState (orbits, juce::dontSendNotification);
}

void DriftPanel::valueTreeRedirected (juce::ValueTree& tree)
{
    if (tree == proc.getValueTreeState().state)
        showView ((bool) tree.getProperty (orbitsViewProperty, false));
}

void DriftPanel::valueTreePropertyChanged (juce::ValueTree& tree, const juce::Identifier& property)
{
    if (property == orbitsViewProperty && tree == proc.getValueTreeState().state)
        showView ((bool) tree.getProperty (orbitsViewProperty, false));
}

std::vector<DriftPanel::ControlInfo> DriftPanel::controls()
{
    return { { &speedKnob, DriftParams::speed }, { &holdButton, DriftParams::hold },
             { &leanKnobs[0], DriftParams::lean[0] }, { &nudgeKnobs[0], DriftParams::nudge[0] }, { &nudgeFromBoxes[0], DriftParams::nudgeFrom[0] },
             { &leanKnobs[1], DriftParams::lean[1] }, { &nudgeKnobs[1], DriftParams::nudge[1] }, { &nudgeFromBoxes[1], DriftParams::nudgeFrom[1] },
             { &channelBox, DriftParams::outChannel } };
}

// ------------------------------------------------------------------------------------------------ fixed artwork

void DriftPanel::paintBackdrop (juce::Graphics& g)
{
    g.setColour (panel());
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);

    // Header: title between two ornament lines
    textIn (g, "STRANGE DRIFT", titleFont(), 390.0f, titleBaseline, goldText(), juce::Justification::centred);
    g.setColour (gold());
    g.fillRect (146.0f, 24.6f, ornamentLeftEnd - 146.0f, 0.8f);
    g.fillRect (ornamentRightStart, 24.6f, 634.0f - ornamentRightStart, 0.8f);
    g.fillEllipse (144.2f, 23.2f, 3.6f, 3.6f);
    g.fillEllipse (634.2f, 23.2f, 3.6f, 3.6f);
    textAt (g, "PARTICLEDOTS", 22.0f, 29.0f, muted(), 11.0f, juce::Justification::centredLeft, 2.5f);
    textAt (g, "v" + juce::String (JucePlugin_VersionString), 758.0f, 29.0f, muted(), 11.0f, juce::Justification::centredRight, 1.5f);

    // Section frames, each with its title set into the top line
    struct Frame { float x, y, w, h; const char* title; };
    const Frame frames[] = { { 14.5f, frameTop, 133.5f, 202.0f, "SPEED" },
                             { 14.5f, 276.5f, 133.5f, 160.0f, "BLEND" },
                             { cardX[0], frameTop, cardW, frameBottom - frameTop, kCardNames[0] },
                             { cardX[1], frameTop, cardW, frameBottom - frameTop, kCardNames[1] },
                             { cardX[2], frameTop, cardW, frameBottom - frameTop, kCardNames[2] },
                             { 14.5f, 450.5f, 430.0f, 38.0f, "MIDI OUT" },
                             { 585.5f, 450.5f, 180.0f, 38.0f, "VIEW" } };
    for (const auto& f : frames)
    {
        g.setColour (gold());
        g.drawRoundedRectangle (f.x, f.y, f.w, f.h, 10.0f, 0.9f);
        const juce::String t (f.title);
        const float tw = widthOf (t, capsFont());
        const float tx = f.x + 18.0f;
        g.setColour (panel());
        g.fillRect (tx - 6.0f, f.y - 5.0f, tw + 12.0f, 10.0f);
        textIn (g, t, capsFont(), tx, f.y + 4.0f, goldText(), juce::Justification::centredLeft);
    }

    // The fixed parts of the flow lines: Speed moves all three circuits; the three circuits make the blend.
    const float drops[3] = { cardX[0] + cardW - 30.0f, cardX[1] + cardW - 30.0f, cardX[2] + cardW - 30.0f };
    stroke (g, run ({ { speedX + ringBig, speedY }, { 153.25f, speedY }, { 153.25f, laneTop }, { drops[2], laneTop }, { drops[2], frameTop } }));
    for (int i = 0; i < 2; ++i)
    {
        stroke (g, run ({ { drops[i], laneTop }, { drops[i], frameTop } }));
        junction (g, drops[i], laneTop);
    }
    node (g, 148.0f, speedY);
    for (float dx : drops) node (g, dx, frameTop);

    const float feeds[3] = { cardX[0] + 98.5f, cardX[1] + 98.5f, cardX[2] + 98.5f };
    stroke (g, run ({ { feeds[2], frameBottom }, { feeds[2], laneBottom }, { 81.25f, laneBottom }, { 81.25f, frameBottom } }));
    for (int i = 0; i < 2; ++i)
    {
        stroke (g, run ({ { feeds[i], frameBottom }, { feeds[i], laneBottom } }));
        junction (g, feeds[i], laneBottom);
    }
    for (float fx : feeds) node (g, fx, frameBottom);
    node (g, 81.25f, frameBottom);

    // Knob range arcs (7:30 round to 4:30) with a dot at each end
    auto arc = [&] (float cx, float cy, float R)
    {
        juce::Path a;
        a.addCentredArc (cx, cy, R, R, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (gold());
        g.strokePath (a, juce::PathStrokeType (0.9f));
        const float d = R * 0.70710678f;
        g.fillEllipse (cx - d - 1.8f, cy + d - 1.8f, 3.6f, 3.6f);
        g.fillEllipse (cx + d - 1.8f, cy + d - 1.8f, 3.6f, 3.6f);
    };

    // Speed
    arc (speedX, speedY, ringBig);
    const float dd = ringBig * 0.70710678f;
    textAt (g, utf8 ("\xe2\x85\x9b\xc3\x97"), speedX - dd, speedY + dd + 15.0f, muted(), 11.0f, juce::Justification::centred, 0.5f);
    textAt (g, utf8 ("512\xc3\x97"), speedX + dd, speedY + dd + 15.0f, muted(), 11.0f, juce::Justification::centred, 0.5f);
    textAt (g, "SPEED", speedX, speedY + 52.0f, text(), 11.0f, juce::Justification::centred, 2.0f);

    // Blend
    textAt (g, "TIDE + GLACIER", 81.25f, 298.0f, muted(), 11.0f, juce::Justification::centred, 1.0f);
    textAt (g, utf8 ("\xe2\x88\x92 RIPPLE (Z)"), 81.25f, 311.0f, muted(), 11.0f, juce::Justification::centred, 1.0f);
    textAt (g, "+", blendX[0], 335.0f, text(), 12.0f);
    textAt (g, utf8 ("\xe2\x88\x92"), blendX[1], 335.0f, text(), 12.0f);
    textAt (g, "CC 112", 81.25f, 426.0f, muted(), 11.0f, juce::Justification::centred, 1.0f);

    // Circuits: the trip label, and ripple's and tide's Lean / Nudge
    for (int c = 0; c < 3; ++c)
    {
        textAt (g, "TRIP", cardX[c] + 14.0f, tripY, muted(), 11.0f, juce::Justification::centredLeft, 1.5f);
        if (c < 2)
        {
            const float lx = cardX[c] + leanDx, nx = cardX[c] + nudgeDx;
            arc (lx, knobY, ringSmall);
            arc (nx, knobY, ringSmall);
            textAt (g, "LEAN", lx, knobY + 41.0f, text(), 11.0f, juce::Justification::centred, 2.0f);
            textAt (g, utf8 ("\xe2\x88\x92  NUDGE  +"), nx, knobY + 41.0f, text(), 11.0f, juce::Justification::centred, 2.0f);
        }
        else
        {
            textAt (g, "NO CONTROLS:", cardX[c] + cardW * 0.5f, 350.0f, muted(), 11.0f, juce::Justification::centred, 1.5f);
            textAt (g, "LEFT TO WANDER ON ITS OWN", cardX[c] + cardW * 0.5f, 368.0f, muted(), 11.0f, juce::Justification::centred, 0.6f);
        }
    }

    // MIDI out
    textAt (g, "CHANNEL", 32.0f, 474.5f, text(), 11.0f, juce::Justification::centredLeft, 1.6f);
    textAt (g, utf8 ("14-BIT CC \xc2\xb7 YOUR NOTES PASS THROUGH"), 182.0f, 474.5f, muted(), 11.0f, juce::Justification::centredLeft, 1.2f);
}

void DriftPanel::resized()
{
    lights.setBounds (getLocalBounds());
    speedKnob.setBounds (juce::roundToInt (speedX - ringBig), juce::roundToInt (speedY - ringBig), 62, 62);
    holdButton.setBounds (33, 190, 90, 34);
    newStartButton.setBounds (36, 232, 90, 20);
    for (int c = 0; c < 2; ++c)
    {
        const int fx = (int) cardX[c];                       // 158.5 -> 158: the knob centres below are whole numbers
        leanKnobs[(size_t) c].setBounds (juce::roundToInt (cardX[c] + leanDx - ringSmall), juce::roundToInt (knobY - ringSmall), 48, 48);
        nudgeKnobs[(size_t) c].setBounds (juce::roundToInt (cardX[c] + nudgeDx - ringSmall), juce::roundToInt (knobY - ringSmall), 48, 48);
        nudgeFromBoxes[(size_t) c].setBounds (fx + 14, 404, (int) cardW - 28, 22);
    }
    channelBox.setBounds (110, 458, 54, 22);
    lightsButton.setBounds (597, 458, 76, 22);
    orbitsButton.setBounds (681, 458, 76, 22);
}

// ================================================================================================
DriftEditor::DriftEditor (DriftProcessor& p)
    : AudioProcessorEditor (&p), panel (p), proc (p)
{
    addAndMakeVisible (panel);

    constrainer.setFixedAspectRatio ((double) kWidth / (double) kHeight);
    constrainer.setSizeLimits (kMinWidth, heightForWidth (kMinWidth), kMaxWidth, heightForWidth (kMaxWidth));
    setConstrainer (&constrainer);
    setResizable (true, true);                       // with the drag corner

    const int saved = (int) proc.getValueTreeState().state.getProperty (widthProperty, kWidth);
    const int width = juce::jlimit (kMinWidth, kMaxWidth, saved);
    setSize (width, heightForWidth (width));
}

DriftEditor::~DriftEditor() = default;

void DriftEditor::paint (juce::Graphics& g)
{
    g.fillAll (DriftStyle::panel());
}

void DriftEditor::resized()
{
    const double scale = juce::jmin ((double) getWidth() / kWidth, (double) getHeight() / kHeight);
    panel.setTransform (juce::AffineTransform::scale ((float) scale));
    panel.setBounds (0, 0, kWidth, kHeight);

    // Keep the chosen size with the project.
    auto& state = proc.getValueTreeState().state;
    if ((int) state.getProperty (widthProperty, -1) != getWidth())
        state.setProperty (widthProperty, getWidth(), nullptr);
}
