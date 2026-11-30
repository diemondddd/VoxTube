#include "PluginEditor.h"

namespace
{
    const juce::Colour kCream  (0xfff3ead2);
    const juce::Colour kYellow (0xffffd98a);

    juce::String fDb (double v)    { return juce::String (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }
    juce::String fPct (double v)   { return juce::String ((int) std::round (v)) + " %"; }
    juce::String fNum (double v)   { return juce::String (v, 1); }
    juce::String fRatio (double v) { return juce::String (v, 1) + ":1"; }
    juce::String fLowCut (double v){ return v <= 20.5 ? juce::String ("off") : juce::String ((int) std::round (v)) + " Hz"; }
    juce::String fDsAmt (double v) { return v <= 0.5 ? juce::String ("off") : juce::String ((int) std::round (v)) + " %"; }
    juce::String fKHz (double v)   { return juce::String (v / 1000.0, 1) + " kHz"; }
    juce::String fMidF (double v)  { return v >= 1000.0 ? fKHz (v) : juce::String ((int) std::round (v)) + " Hz"; }
    juce::String fAttack (double v){ return v < 10.0 ? juce::String (v, 1) + " ms" : juce::String ((int) std::round (v)) + " ms"; }
    juce::String fRelease (double v)
    {
        return v < 1000.0 ? juce::String ((int) std::round (v)) + " ms" : juce::String (v / 1000.0, 2) + " s";
    }
}

// ============================================================================
void VoxLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float a0, float a1, juce::Slider& s)
{
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float R = (float) juce::jmin (w, h) * 0.5f - 8.0f;
    const float ang = a0 + pos * (a1 - a0);

    // tick dots (one per step for stepped knobs)
    const int steps = (int) s.getProperties().getWithDefault ("steps", 0);
    const int nDots = steps > 1 ? steps : 11;
    g.setColour (kCream);
    for (int i = 0; i < nDots; ++i)
    {
        const float a = a0 + (float) i / (float) (nDots - 1) * (a1 - a0);
        const float rd = R + 6.0f;
        g.fillEllipse (c.x + std::sin (a) * rd - 1.7f, c.y - std::cos (a) * rd - 1.7f, 3.4f, 3.4f);
    }

    // fluted body (7 flutes)
    juce::Path body;
    const int pts = 140;
    for (int i = 0; i <= pts; ++i)
    {
        const float t  = (float) i / (float) pts * juce::MathConstants<float>::twoPi;
        const float rr = R * (0.94f + 0.06f * std::cos (7.0f * t));
        const float px = c.x + std::sin (t) * rr;
        const float py = c.y - std::cos (t) * rr;
        if (i == 0) body.startNewSubPath (px, py); else body.lineTo (px, py);
    }
    body.closeSubPath();

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillPath (body, juce::AffineTransform::translation (1.5f, 3.0f));

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4a4e), c.x - R * 0.5f, c.y - R * 0.6f,
                                             juce::Colour (0xff050506), c.x + R * 0.7f, c.y + R * 0.8f, false));
    g.fillPath (body);
    g.setColour (juce::Colours::black);
    g.strokePath (body, juce::PathStrokeType (1.0f));

    // glossy cap
    const float cr = R * 0.70f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c2c30), c.x - cr * 0.4f, c.y - cr * 0.6f,
                                             juce::Colour (0xff09090a), c.x + cr * 0.5f, c.y + cr * 0.7f, false));
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.0f);

    // pointer
    const float r0 = R * 0.12f, r1 = R * 0.96f;
    g.setColour (juce::Colours::white.withAlpha (0.96f));
    g.drawLine (c.x + std::sin (ang) * r0, c.y - std::cos (ang) * r0,
                c.x + std::sin (ang) * r1, c.y - std::cos (ang) * r1, 2.6f);
}

// ============================================================================
KnobCell::KnobCell (juce::AudioProcessorValueTreeState& apvts, const juce::String& id,
                    const juce::String& t, const juce::String& mn, const juce::String& mx,
                    std::function<juce::String (double)> fmt)
    : title (t), minText (mn), maxText (mx)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setMouseDragSensitivity (220);
    addAndMakeVisible (slider);

    if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
        slider.getProperties().set ("steps", cp->choices.size());

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, slider);

    if (fmt)
        slider.textFromValueFunction = std::move (fmt);   // after the attachment, which installs its own

    slider.onValueChange = [this] { repaint(); };
    setSize (86, 106);
}

void KnobCell::resized()
{
    slider.setBounds (11, 4, 64, 64);
}

void KnobCell::paint (juce::Graphics& g)
{
    g.setColour (kCream.withAlpha (0.85f));
    g.setFont (10.0f);
    g.drawText (minText, 0, 58, 30, 12, juce::Justification::centredRight);
    g.drawText (maxText, 56, 58, 30, 12, juce::Justification::centredLeft);

    g.setColour (kCream);
    g.setFont (11.5f);
    g.drawText (title, 0, 76, getWidth(), 14, juce::Justification::centred);

    g.setColour (kYellow);
    g.setFont (11.0f);
    g.drawText (slider.getTextFromValue (slider.getValue()), 0, 90, getWidth(), 14, juce::Justification::centred);
}

// ============================================================================
BatSwitch::BatSwitch (juce::AudioProcessorValueTreeState& apvts, const juce::String& id,
                      const juce::String& t, const juce::StringArray& l)
    : title (t), labels (l), param (apvts.getParameter (id)),
      attachment (*apvts.getParameter (id), [this] (float v)
                  {
                      pos = juce::jlimit (0, juce::jmax (0, count - 1), juce::roundToInt (v));
                      repaint();
                  })
{
    count = labels.size();
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setSize (86, 106);
}

void BatSwitch::mouseDown (const juce::MouseEvent&)
{
    attachment.setValueAsCompleteGesture ((float) ((pos + 1) % juce::jmax (1, count)));
}

void BatSwitch::paint (juce::Graphics& g)
{
    const float px = (float) getWidth() * 0.5f, py = 54.0f;
    const float angles3[3] = { -40.0f, 0.0f, 40.0f };
    const float angles2[2] = { -38.0f, 38.0f };
    auto angleDeg = [&] (int i) { return count == 3 ? angles3[i] : (count == 2 ? angles2[i] : 0.0f); };

    // position captions around the switch
    g.setFont (10.0f);
    for (int i = 0; i < count; ++i)
    {
        const float a = juce::degreesToRadians (angleDeg (i));
        const float r = count == 3 ? (i == 1 ? 48.0f : 40.0f) : 38.0f;
        g.setColour (i == pos ? kYellow : kCream.withAlpha (0.85f));
        g.drawText (labels[i], juce::Rectangle<float> (px + std::sin (a) * r - 26.0f,
                                                       py - std::cos (a) * r - 6.0f, 52.0f, 12.0f),
                    juce::Justification::centred);
    }

    // base plate
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (px - 16.0f, py - 13.0f, 32.0f, 32.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffc4c8ce), px - 12.0f, py - 14.0f,
                                             juce::Colour (0xff50545a), px + 12.0f, py + 14.0f, false));
    g.fillEllipse (px - 16.0f, py - 16.0f, 32.0f, 32.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (px - 16.0f, py - 16.0f, 32.0f, 32.0f, 1.2f);

    // lever
    const float a = juce::degreesToRadians (angleDeg (juce::jlimit (0, juce::jmax (0, count - 1), pos)));
    juce::Path lever;
    lever.addRoundedRectangle (-3.5f, -26.0f, 7.0f, 26.0f, 3.0f);
    g.setColour (juce::Colour (0xff131316));
    g.fillPath (lever, juce::AffineTransform::rotation (a).translated (px, py));
    const float tx = px + std::sin (a) * 26.0f, ty = py - std::cos (a) * 26.0f;
    g.setColour (juce::Colour (0xff1c1c20));
    g.fillEllipse (tx - 5.5f, ty - 5.5f, 11.0f, 11.0f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.fillEllipse (tx - 3.0f, ty - 4.0f, 4.0f, 3.0f);

    // title + current position
    g.setColour (kCream);
    g.setFont (11.5f);
    g.drawText (title, 0, 76, getWidth(), 14, juce::Justification::centred);
    g.setColour (kYellow);
    g.setFont (11.0f);
    g.drawText (labels[juce::jlimit (0, juce::jmax (0, count - 1), pos)], 0, 90, getWidth(), 14,
                juce::Justification::centred);
}

// ============================================================================
float VuMeter::vuNorm (float vuDb) noexcept
{
    return juce::jlimit (0.0f, 1.0f, std::pow (10.0f, vuDb / 20.0f) / 1.4125f);   // 0 VU at ~71 %
}

void VuMeter::tick()
{
    needle += 0.35f * (target - needle);
    repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0a0a0b));
    g.fillRoundedRectangle (b, 9.0f);
    g.setColour (juce::Colour (0xff3a3a3d));
    g.drawRoundedRectangle (b.reduced (1.0f), 9.0f, 1.5f);

    auto face = b.reduced (8.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe4cf8b), face.getX(), face.getY(),
                                             juce::Colour (0xfffaf0c6), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, 4.0f);

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (face.toNearestInt());

    const float cx = face.getCentreX();
    const float cy = face.getBottom() + 16.0f;
    const float L  = face.getHeight() * 0.98f;
    auto angleOf = [] (float n) { return (n - 0.5f) * 1.9f; };
    auto pt = [&] (float n, float r)
    {
        const float a = angleOf (n);
        return juce::Point<float> (cx + std::sin (a) * r, cy - std::cos (a) * r);
    };

    const bool levelMode = (mode != 1);

    // scale arc
    juce::Path arc;
    arc.addCentredArc (cx, cy, L * 0.90f, L * 0.90f, 0.0f, angleOf (0.0f), angleOf (1.0f), true);
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.strokePath (arc, juce::PathStrokeType (1.2f));

    if (levelMode)
    {
        juce::Path red;
        red.addCentredArc (cx, cy, L * 0.93f, L * 0.93f, 0.0f, angleOf (vuNorm (0.0f)), angleOf (1.0f), true);
        g.setColour (juce::Colour (0xffc4261b));
        g.strokePath (red, juce::PathStrokeType (4.0f));
    }

    static const float levelTicks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
    static const float grTicks[]    = { 0, 2, 4, 6, 8, 10, 15, 20 };

    auto drawTick = [&] (float norm, const juce::String& text, bool red)
    {
        const auto p0 = pt (norm, L * 0.90f);
        const auto p1 = pt (norm, L * 0.98f);
        g.setColour (red ? juce::Colour (0xffb01f16) : juce::Colours::black.withAlpha (0.9f));
        g.drawLine (p0.x, p0.y, p1.x, p1.y, 1.3f);
        const auto pl = pt (norm, L * 0.78f);
        g.setFont (10.0f);
        g.drawText (text, juce::Rectangle<float> (pl.x - 12.0f, pl.y - 6.0f, 24.0f, 12.0f),
                    juce::Justification::centred);
    };

    if (levelMode)
        for (float v : levelTicks)
            drawTick (vuNorm (v), juce::String (v > 0 ? "+" : "") + juce::String ((int) v), v > 0);
    else
        for (float v : grTicks)
            drawTick (v / 20.0f, juce::String ((int) v), false);

    // captions
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.setFont (10.0f);
    const char* modeText[] = { "INPUT", "GAIN REDUCTION dB", "OUTPUT" };
    g.drawText (modeText[juce::jlimit (0, 2, mode)], face.getX() + 8.0f, face.getY() + 6.0f, 130.0f, 12.0f,
                juce::Justification::centredLeft);
    g.setFont (13.0f);
    g.drawText ("VOXTUBE", face.getX(), face.getY() + face.getHeight() * 0.50f, face.getWidth(), 16.0f,
                juce::Justification::centred);
    g.setFont (11.0f);
    g.drawText ("VU", face.getRight() - 38.0f, face.getBottom() - 22.0f, 30.0f, 14.0f,
                juce::Justification::centredRight);

    // needle
    const auto tip = pt (needle, L * 0.97f);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.drawLine (cx + 2.0f, cy + 1.0f, tip.x + 2.0f, tip.y + 1.0f, 1.8f);
    g.setColour (juce::Colour (0xff101010));
    g.drawLine (cx, cy, tip.x, tip.y, 1.7f);
    g.fillEllipse (cx - 11.0f, cy - 11.0f, 22.0f, 22.0f);

    // glass sheen
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), face.getX(), face.getY(),
                                             juce::Colours::white.withAlpha (0.0f), face.getX(), face.getCentreY(), false));
    g.fillRoundedRectangle (face, 4.0f);
}

// ============================================================================
void VoxTubeEditor::addKnob (const char* id, const char* title, const char* mn, const char* mx,
                             int x, int y, std::function<juce::String (double)> fmt)
{
    auto k = std::make_unique<KnobCell> (processor.apvts, id, title, mn, mx, std::move (fmt));
    k->setTopLeftPosition (x, y);
    addAndMakeVisible (*k);
    cells.push_back (std::move (k));
}

void VoxTubeEditor::addSwitch (const char* id, const char* title, const juce::StringArray& labels, int x, int y)
{
    auto s = std::make_unique<BatSwitch> (processor.apvts, id, title, labels);
    s->setTopLeftPosition (x, y);
    addAndMakeVisible (*s);
    cells.push_back (std::move (s));
}

VoxTubeEditor::VoxTubeEditor (VoxTubeProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    setResizable (false, false);
    setSize (1180, 520);

    // row 1: input / de-esser, compressor, VU
    int x = 48, y = 62;
    addKnob ("inGain", "INPUT",        "-12", "+12",  x,       y, fDb);
    addKnob ("lowCut", "LOW CUT",      "off", "400",  x + 86,  y, fLowCut);
    addKnob ("dsFreq", "DE-ESS FREQ",  "3k",  "10k",  x + 172, y, fKHz);
    addKnob ("dsAmt",  "DE-ESS",       "off", "max",  x + 258, y, fDsAmt);

    x = 418;
    addKnob ("gain",    "GAIN",      "0",    "+30",  x,       y, fDb);
    addKnob ("ratio",   "RATIO",     "2:1",  "10:1", x + 86,  y, fRatio);
    addKnob ("thresh",  "THRESHOLD", "-40",  "0",    x + 172, y, fDb);
    addKnob ("attack",  "ATTACK",    "fast", "slow", x + 258, y, fAttack);
    addKnob ("release", "RELEASE",   "fast", "slow", x + 344, y, fRelease);

    addAndMakeVisible (vu);
    vu.setBounds (878, 38, 262, 134);

    // row 2: parallel / mode switches, saturation, output
    x = 48; y = 216;
    addKnob ("mix",   "PARALLEL MIX", "dry", "comp", x,      y, fPct);
    addKnob ("scHpf", "SC FILTER",    "off", "300",  x + 86, y, fLowCut);
    addSwitch ("cmode",    "ATT/REL SELECT", { "fixed", "fix./man.", "manual" }, x + 172, y);
    addSwitch ("autoGain", "AUTO GAIN",      { "off", "auto" },                  x + 258, y);
    addSwitch ("meter",    "METER",          { "input", "comp.", "output" },     x + 344, y);

    addKnob ("drive",     "DRIVE",     "0",   "max",  506, y, fPct);
    addKnob ("character", "CHARACTER", "odd", "even", 592, y, fPct);
    addKnob ("outGain",   "OUTPUT",    "-24", "+12",  704, y, fDb);
    lampBounds = { 790, y + 14, 86, 56 };

    // row 3: equalizer
    y = 370;
    addKnob ("lfFreq",  "LF FREQ",  "20", "100", 48,  y);
    addKnob ("lfBoost", "LF BOOST", "0",  "10",  134, y, fNum);
    addKnob ("lfAtten", "LF ATTEN", "0",  "10",  220, y, fNum);

    addKnob ("midFreq", "MID FREQ", "200", "8k",  316, y, fMidF);
    addKnob ("midGain", "MID GAIN", "-12", "+12", 402, y, fDb);

    addKnob ("hfFreq",  "HF FREQ",   "3k",    "16k",   498, y);
    addKnob ("hfBoost", "HF BOOST",  "0",     "10",    584, y, fNum);
    addKnob ("hfBw",    "BANDWIDTH", "sharp", "broad", 670, y, fNum);

    addKnob ("attFreq", "ATTEN FREQ", "5k", "20k", 766, y);
    addKnob ("hfAtten", "HF ATTEN",   "0",  "10",  852, y, fNum);

    addSwitch ("eqPost", "EQ POSITION", { "pre", "post" }, 948, y);

    sections = {
        { { 40, 36, 360, 138 },   "INPUT / DE-ESSER" },
        { { 410, 36, 446, 138 },  "COMPRESSOR" },
        { { 40, 190, 446, 138 },  "MODE / PARALLEL" },
        { { 496, 190, 188, 138 }, "TUBE SATURATION" },
        { { 694, 190, 188, 138 }, "OUTPUT" },
        { { 40, 344, 1002, 138 }, "EQUALIZER" }
    };

    captions = {
        { { 56, 370 - 22 + 4 }, "" }
    };
    captions.clear();

    startTimerHz (30);
}

VoxTubeEditor::~VoxTubeEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxTubeEditor::timerCallback()
{
    const int mode = juce::jlimit (0, 2, (int) (processor.apvts.getRawParameterValue ("meter")->load() + 0.5f));

    float norm;
    if (mode == 1)
        norm = juce::jlimit (0.0f, 1.0f, processor.meterGr.load() / 20.0f);
    else
        norm = VuMeter::vuNorm ((mode == 0 ? processor.meterIn : processor.meterOut).load() + 18.0f);

    vu.setMode (mode);
    vu.setTargetNorm (norm);
    vu.tick();

    const float outDb = processor.meterOut.load();
    const float lampTarget = juce::jlimit (0.0f, 1.0f, (outDb + 45.0f) / 40.0f);
    lampLevel += 0.2f * (lampTarget - lampLevel);
    repaint (lampBounds);
}

void VoxTubeEditor::paintLamp (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto c = area.getCentre();
    const float rad = 19.0f;

    if (lampLevel > 0.02f)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff9a2e).withAlpha (0.55f * lampLevel), c.x, c.y,
                                                 juce::Colours::transparentBlack, c.x + rad * 2.3f, c.y, true));
        g.fillEllipse (c.x - rad * 2.3f, c.y - rad * 2.3f, rad * 4.6f, rad * 4.6f);
    }

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffdadce0), c.x - rad, c.y - rad,
                                             juce::Colour (0xff4a4d52), c.x + rad, c.y + rad, false));
    g.fillEllipse (c.x - rad - 4.0f, c.y - rad - 4.0f, (rad + 4.0f) * 2.0f, (rad + 4.0f) * 2.0f);

    const auto dark  = juce::Colour (0xff3a1606);
    const auto light = juce::Colour (0xffffc15a);
    const auto glass = dark.interpolatedWith (light, lampLevel);
    g.setGradientFill (juce::ColourGradient (glass.brighter (0.4f), c.x - 3.0f, c.y - 4.0f,
                                             glass.darker (0.5f), c.x + rad, c.y + rad, true));
    g.fillEllipse (c.x - rad, c.y - rad, rad * 2.0f, rad * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillEllipse (c.x - 9.0f, c.y - 13.0f, 12.0f, 7.0f);
}

void VoxTubeEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float W = bounds.getWidth(), H = bounds.getHeight();

    // wooden cheeks
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe2bf82), 0.0f, 0.0f,
                                             juce::Colour (0xffbf9856), 0.0f, H, false));
    g.fillRect (bounds);
    for (float yy = 0.0f; yy < H; yy += 2.5f)
    {
        const float a = 0.04f + 0.05f * (0.5f + 0.5f * std::sin (yy * 0.9f + 3.0f * std::sin (yy * 0.07f)));
        g.setColour (juce::Colour (0xff7a5326).withAlpha (a));
        g.fillRect (0.0f, yy, W, 1.0f);
    }

    // blue front panel
    const auto panel = juce::Rectangle<float> (18.0f, 14.0f, W - 36.0f, H - 28.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3f80c0), 0.0f, panel.getY(),
                                             juce::Colour (0xff22528a), 0.0f, panel.getBottom(), false));
    g.fillRoundedRectangle (panel, 4.0f);
    for (float yy = panel.getY(); yy < panel.getBottom(); yy += 2.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (((int) yy % 4 == 0) ? 0.025f : 0.012f));
        g.fillRect (panel.getX(), yy, panel.getWidth(), 1.0f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (panel, 4.0f, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (panel.reduced (2.0f), 3.0f, 1.0f);

    // screws
    for (auto sc : { juce::Point<float> (panel.getX() + 14.0f, panel.getY() + 14.0f),
                     juce::Point<float> (panel.getRight() - 14.0f, panel.getY() + 14.0f),
                     juce::Point<float> (panel.getX() + 14.0f, panel.getBottom() - 14.0f),
                     juce::Point<float> (panel.getRight() - 14.0f, panel.getBottom() - 14.0f) })
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe0e2e6), sc.x - 4.0f, sc.y - 4.0f,
                                                 juce::Colour (0xff5a5d63), sc.x + 4.0f, sc.y + 4.0f, false));
        g.fillEllipse (sc.x - 5.0f, sc.y - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawLine (sc.x - 3.5f, sc.y + 1.5f, sc.x + 3.5f, sc.y - 1.5f, 1.4f);
    }

    // section frames
    for (const auto& s : sections)
    {
        const auto box = s.box.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.12f));
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (kCream.withAlpha (0.40f));
        g.drawRoundedRectangle (box, 6.0f, 1.2f);
        g.setColour (kCream);
        g.setFont (11.0f);
        g.drawText (s.title, s.box.getX() + 10, s.box.getY() + 4, 260, 16, juce::Justification::centredLeft);
    }

    // EQ group captions
    g.setColour (kCream.withAlpha (0.75f));
    g.setFont (10.0f);
    g.drawText ("LOW",        48,  350, 258, 12, juce::Justification::centred);
    g.drawText ("MID",        316, 350, 172, 12, juce::Justification::centred);
    g.drawText ("HIGH BOOST", 498, 350, 258, 12, juce::Justification::centred);
    g.drawText ("HIGH ATTEN", 766, 350, 172, 12, juce::Justification::centred);

    // brand block
    g.setColour (kCream);
    g.setFont (46.0f);
    g.drawText ("VOX-TUBE", 898, 196, 250, 50, juce::Justification::centredLeft);
    g.setFont (15.0f);
    g.drawText ("VOCAL CHANNEL", 900, 246, 240, 20, juce::Justification::centredLeft);
    g.setFont (11.0f);
    g.setColour (kCream.withAlpha (0.8f));
    g.drawText ("DE-ESSER / COMPRESSOR / EQ / SATURATION", 900, 270, 250, 16, juce::Justification::centredLeft);
    g.drawText ("REAL-TIME PARALLEL COMPRESSION", 900, 286, 250, 16, juce::Justification::centredLeft);

    // tube lamp
    paintLamp (g, lampBounds.toFloat());
}
