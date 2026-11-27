#include "PluginEditor.h"

using namespace juce;

static constexpr int kW = 560, kH = 780, kWood = 28;

static Font uiFont (float h, bool bold = true)
{
    return Font (FontOptions (h).withStyle (bold ? "Bold" : "Regular"));
}

//==============================================================================
// LookAndFeel
//==============================================================================
Mateo73LookAndFeel::Mateo73LookAndFeel()
{
    setColour (BubbleComponent::backgroundColourId, Col::well.withAlpha (0.95f));
    setColour (BubbleComponent::outlineColourId, Col::ice.withAlpha (0.6f));
    setColour (TooltipWindow::textColourId, Col::ink);
    setColour (Label::textColourId, Col::ink);
}

Font Mateo73LookAndFeel::getSliderPopupFont (Slider&) { return uiFont (13.0f); }
int  Mateo73LookAndFeel::getSliderPopupPlacement (Slider&) { return BubbleComponent::above; }

void Mateo73LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h,
                                           float pos, float startAngle, float endAngle, Slider& s)
{
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);
    const StringArray labels = StringArray::fromTokens (s.getProperties()["labels"].toString(), "|", "");
    const bool hasLabels = s.getProperties()["labels"].toString().isNotEmpty();
    const bool bipolar   = (bool) s.getProperties()["bipolar"];
    const bool stepped   = (bool) s.getProperties()["stepped"];

    auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float margin = hasLabels ? 19.0f : 6.0f;
    const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f - margin;
    const auto c = area.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    auto pointAt = [c] (float radius, float a) { return Point<float> (c.x + radius * std::sin (a), c.y - radius * std::cos (a)); };

    // ---- scale: dots / ticks ---------------------------------------------
    const int steps = stepped ? roundToInt ((s.getMaximum() - s.getMinimum()) / jmax (1.0, s.getInterval())) + 1 : 11;
    for (int i = 0; i < steps; ++i)
    {
        const float a = startAngle + (float) i / (float) (steps - 1) * (endAngle - startAngle);
        const auto p = pointAt (R + 4.0f, a);
        const bool active = stepped ? std::abs ((float) i / (float) (steps - 1) - pos) < 0.001f : false;
        g.setColour (active ? accent : Col::inkDim.withAlpha (0.75f));
        const float d = stepped ? (active ? 4.5f : 3.0f) : 2.2f;
        g.fillEllipse (Rectangle<float> (d, d).withCentre (p));
    }

    // ---- labels -------------------------------------------------------------
    if (hasLabels && labels.size() > 1)
    {
        g.setFont (uiFont (jlimit (9.0f, 11.5f, R * 0.22f)));
        for (int i = 0; i < labels.size(); ++i)
        {
            if (labels[i].isEmpty()) continue;
            const float a = startAngle + (float) i / (float) (labels.size() - 1) * (endAngle - startAngle);
            const auto p = pointAt (R + 13.0f, a);
            g.setColour (Col::inkDim);
            g.drawText (labels[i], Rectangle<float> (34.0f, 13.0f).withCentre (p), Justification::centred);
        }
    }

    // ---- value arc -----------------------------------------------------------
    const float ra = R * 0.90f;
    Path track;
    track.addCentredArc (c.x, c.y, ra, ra, 0.0f, startAngle, endAngle, true);
    g.setColour (Col::well.withAlpha (0.85f));
    g.strokePath (track, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, ra, ra, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (accent.withAlpha (0.25f));
        g.strokePath (arc, PathStrokeType (8.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (arc, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // ---- body ----------------------------------------------------------------
    const float rb = R * 0.74f;
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (Rectangle<float> (rb * 2.0f, rb * 2.0f).withCentre (c.translated (0.0f, rb * 0.12f)).expanded (2.0f));

    g.setGradientFill (ColourGradient (Colour (0xff6f8091), c.x - rb * 0.45f, c.y - rb * 0.55f,
                                       Colour (0xff1e262f), c.x + rb * 0.7f, c.y + rb * 0.9f, true));
    g.fillEllipse (Rectangle<float> (rb * 2.0f, rb * 2.0f).withCentre (c));
    g.setColour (Colours::white.withAlpha (0.18f));
    g.drawEllipse (Rectangle<float> (rb * 2.0f, rb * 2.0f).withCentre (c).reduced (0.5f), 1.0f);

    // knurled edge
    g.setColour (Colours::black.withAlpha (0.22f));
    for (int i = 0; i < 48; ++i)
    {
        const float a = (float) i / 48.0f * MathConstants<float>::twoPi;
        g.drawLine (Line<float> (pointAt (rb * 0.86f, a), pointAt (rb * 0.98f, a)), 1.0f);
    }

    // cap
    const float rc = rb * 0.72f;
    g.setGradientFill (ColourGradient (Colour (0xff5b6a7a), c.x, c.y - rc, Colour (0xff303b46), c.x, c.y + rc, false));
    g.fillEllipse (Rectangle<float> (rc * 2.0f, rc * 2.0f).withCentre (c));
    g.setColour (Colours::white.withAlpha (0.10f));
    g.drawEllipse (Rectangle<float> (rc * 2.0f, rc * 2.0f).withCentre (c).reduced (0.5f), 1.0f);

    // pointer
    const auto p1 = pointAt (rb * 0.22f, angle), p2 = pointAt (rb * 0.90f, angle);
    g.setColour (accent.withAlpha (0.3f));
    g.drawLine (Line<float> (p1, p2), 6.0f);
    g.setColour (accent.brighter (0.2f));
    g.drawLine (Line<float> (p1, p2), 3.0f);
    g.setColour (Col::white);
    g.fillEllipse (Rectangle<float> (4.0f, 4.0f).withCentre (pointAt (rb * 0.80f, angle)));

    if (! s.isEnabled())
    {
        g.setColour (Col::panelL2.withAlpha (0.5f));
        g.fillEllipse (Rectangle<float> (R * 2.0f, R * 2.0f).withCentre (c));
    }
}

void Mateo73LookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h,
                                           float sliderPos, float, float, Slider::SliderStyle, Slider&)
{
    const float cx = (float) x + (float) w * 0.5f;

    // slot
    auto slot = Rectangle<float> (cx - 4.0f, (float) y - 6.0f, 8.0f, (float) h + 12.0f);
    g.setColour (Col::well);
    g.fillRoundedRectangle (slot, 4.0f);
    g.setColour (Colours::white.withAlpha (0.25f));
    g.drawRoundedRectangle (slot.expanded (1.0f), 5.0f, 1.0f);

    // cap
    auto cap = Rectangle<float> (46.0f, 28.0f).withCentre ({ cx, sliderPos });
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (cap.translated (0.0f, 4.0f).expanded (1.0f), 6.0f);
    g.setGradientFill (ColourGradient (Colour (0xff4a5561), cap.getX(), cap.getY(),
                                       Colour (0xff12171c), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 6.0f);
    g.setColour (Colours::white.withAlpha (0.08f));
    for (int i = 1; i <= 4; ++i)
        g.drawHorizontalLine ((int) (cap.getY() + (float) i * cap.getHeight() / 5.0f), cap.getX() + 5.0f, cap.getRight() - 5.0f);
    g.setColour (Col::ice);
    g.fillRoundedRectangle (cap.getX() + 3.0f, sliderPos - 1.25f, cap.getWidth() - 6.0f, 2.5f, 1.0f);
    g.setColour (Colours::white.withAlpha (0.15f));
    g.drawRoundedRectangle (cap.reduced (0.5f), 6.0f, 1.0f);
}

//==============================================================================
// Switch / LED button / meter
//==============================================================================
void SwitchToggle::paintButton (Graphics& g, bool isHighlighted, bool)
{
    auto r = getLocalBounds().toFloat();
    const float pillW = 40.0f, pillH = 20.0f;
    auto pill = Rectangle<float> (pillW, pillH).withCentre (r.getCentre());
    const bool onState = getToggleState();

    g.setFont (uiFont (12.0f));
    g.setColour (onState ? Col::inkDark.withAlpha (0.55f) : Col::inkDark);
    g.drawText (off, Rectangle<float> (r.getX(), r.getY(), pill.getX() - r.getX() - 6.0f, r.getHeight()), Justification::centredRight);
    g.setColour (onState ? Col::inkDark : Col::inkDark.withAlpha (0.55f));
    g.drawText (on, Rectangle<float> (pill.getRight() + 6.0f, r.getY(), r.getRight() - pill.getRight() - 6.0f, r.getHeight()), Justification::centredLeft);

    g.setColour (onState ? Col::blue.withAlpha (0.9f) : Col::well);
    g.fillRoundedRectangle (pill, pillH * 0.5f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (pill.reduced (0.5f), pillH * 0.5f, 1.0f);

    auto thumb = Rectangle<float> (pillH - 4.0f, pillH - 4.0f)
                   .withCentre ({ onState ? pill.getRight() - pillH * 0.5f : pill.getX() + pillH * 0.5f, pill.getCentreY() });
    g.setGradientFill (ColourGradient (Col::white, thumb.getX(), thumb.getY(), Colour (0xffaab4bf), thumb.getX(), thumb.getBottom(), false));
    g.fillEllipse (thumb);
    if (isHighlighted)
    {
        g.setColour (Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (pill.expanded (1.5f), pillH * 0.5f + 1.5f, 1.0f);
    }
}

void LedButton::paintButton (Graphics& g, bool isHighlighted, bool isDown)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool onState = getToggleState();

    g.setGradientFill (ColourGradient (Colour (0xff5d6c7c), r.getX(), r.getY(), Colour (0xff2b3540), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (isHighlighted ? Colours::white.withAlpha (0.35f) : Colours::white.withAlpha (0.15f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
    if (isDown) { g.setColour (Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r, 6.0f); }

    auto led = Rectangle<float> (8.0f, 8.0f).withCentre ({ r.getX() + 14.0f, r.getCentreY() });
    if (onState)
    {
        g.setColour (Col::ice.withAlpha (0.35f));
        g.fillEllipse (led.expanded (4.0f));
    }
    g.setColour (onState ? Col::ice : Col::well);
    g.fillEllipse (led);

    g.setColour (onState ? Col::ink : Col::inkDim);
    g.setFont (uiFont (13.0f));
    g.drawText (getButtonText(), r.withTrimmedLeft (22.0f), Justification::centred);
}

void VuMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Col::well);
    g.fillRoundedRectangle (r, 4.0f);

    auto inner = r.reduced (3.0f, 4.0f);
    const float minDb = -48.0f, maxDb = 6.0f;
    auto toY = [&] (float db) { return jmap (jlimit (minDb, maxDb, db), minDb, maxDb, inner.getBottom(), inner.getY()); };

    ColourGradient grad (Colour (0xffff5a4e), 0.0f, toY (maxDb), Colour (0xff3fcf8e), 0.0f, toY (minDb), false);
    grad.addColour ((double) ((maxDb - 0.0f) / (maxDb - minDb)), Colour (0xfff2d34a));
    grad.addColour ((double) ((maxDb + 12.0f) / (maxDb - minDb)), Colour (0xff7fe0a0));

    const float bw = (inner.getWidth() - 2.0f) * 0.5f;
    for (int c = 0; c < 2; ++c)
    {
        auto bar = Rectangle<float> (inner.getX() + (float) c * (bw + 2.0f), inner.getY(), bw, inner.getHeight());
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillRect (bar);
        const float db = Decibels::gainToDecibels (lvl[c], -100.0f);
        if (db > minDb)
        {
            g.setGradientFill (grad);
            g.fillRect (bar.withTop (toY (db)));
        }
    }
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawHorizontalLine ((int) toY (0.0f), inner.getX(), inner.getRight());
}

//==============================================================================
// Editor
//==============================================================================
Mateo1073AudioProcessorEditor::Mateo1073AudioProcessorEditor (Mateo1073AudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    setupKnob (gainKnob,    IDs::gain,    Col::red,   "-20||-10||0||+10|30||40||50||60||70||80", false);
    setupKnob (hfKnob,      IDs::hfGain,  Col::ice,   "-16|-8|0|+8|+16", true);
    setupKnob (hpfKnob,     IDs::hpf,     Col::blue,  "OFF|50|80|160|300", false);
    setupKnob (midFreqKnob, IDs::midFreq, Col::amber, ".36|.7|1.6|3.2|4.8|7.2", false);
    setupKnob (midGainKnob, IDs::midGain, Col::ice,   "-18|-9|0|+9|+18", true);
    setupKnob (lfFreqKnob,  IDs::lfFreq,  Col::amber, "OFF|35|60|110|220", false);
    setupKnob (lfGainKnob,  IDs::lfGain,  Col::ice,   "-16|-8|0|+8|+16", true);
    setupKnob (outKnob,     IDs::output,  Col::white, "-24|-12|0|+12", false);
    outKnob.getProperties().set ("bipolar", false);

    for (auto* s : { &gainKnob, &hpfKnob, &midFreqKnob, &lfFreqKnob })
        s->getProperties().set ("stepped", true);

    fader.setSliderStyle (Slider::LinearVertical);
    fader.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    fader.setPopupDisplayEnabled (true, false, this);
    addAndMakeVisible (fader);
    sAtt.push_back (std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, IDs::fader, fader));
    fader.setDoubleClickReturnValue (true, 0.0);

    faderValue.setJustificationType (Justification::centred);
    faderValue.setFont (uiFont (12.0f));
    faderValue.setColour (Label::textColourId, Col::ink);
    faderValue.setColour (Label::backgroundColourId, Col::well);
    faderValue.setText (fader.getTextFromValue (fader.getValue()), dontSendNotification);
    addAndMakeVisible (faderValue);

    auto addButton = [this] (Button& b, const char* id)
    {
        addAndMakeVisible (b);
        bAtt.push_back (std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, b));
    };
    addButton (micZ, IDs::micZ);
    addButton (pad, IDs::pad);
    addButton (power, IDs::power);
    addButton (eql, IDs::eql);
    addButton (phase, IDs::phase);

    addAndMakeVisible (vu);

    setSize (kW, kH);
    startTimerHz (30);
}

Mateo1073AudioProcessorEditor::~Mateo1073AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Mateo1073AudioProcessorEditor::setupKnob (Slider& s, const char* paramId, Colour accent,
                                               const String& labels, bool bipolar)
{
    s.setSliderStyle (Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    s.setRotaryParameters (MathConstants<float>::pi * 1.22f, MathConstants<float>::pi * 2.78f, true);
    s.setColour (Slider::rotarySliderFillColourId, accent);
    s.setPopupDisplayEnabled (true, true, this, 1200);
    s.setMouseDragSensitivity (220);
    s.getProperties().set ("labels", labels);
    s.getProperties().set ("bipolar", bipolar);
    addAndMakeVisible (s);
    sAtt.push_back (std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, s));
    if (bipolar) s.setDoubleClickReturnValue (true, 0.0);
}

void Mateo1073AudioProcessorEditor::timerCallback()
{
    for (size_t c = 0; c < 2; ++c)
    {
        const float v = proc.meter[c].exchange (0.0f);
        shown[c] = jmax (v, shown[c] * 0.86f);
    }
    vu.setLevels (shown[0], shown[1]);
    faderValue.setText (fader.getTextFromValue (fader.getValue()), dontSendNotification);

    const bool on = power.getToggleState();
    for (Component* c : { (Component*) &gainKnob, (Component*) &hfKnob, (Component*) &hpfKnob, (Component*) &midFreqKnob,
                          (Component*) &midGainKnob, (Component*) &lfFreqKnob, (Component*) &lfGainKnob })
        c->setAlpha (on ? 1.0f : 0.45f);
}

//==============================================================================
void Mateo1073AudioProcessorEditor::drawWood (Graphics& g)
{
    auto all = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Colour (0xffc28b52), 0.0f, 0.0f, Colour (0xff935f30), all.getRight(), all.getBottom(), false));
    g.fillRoundedRectangle (all, 6.0f);

    auto inner = all.reduced ((float) kWood);
    Random rnd (1073);

    auto grain = [&] (Rectangle<float> piece, bool horizontal)
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (piece.toNearestInt());
        const float len = horizontal ? piece.getWidth() : piece.getHeight();
        const float span = horizontal ? piece.getHeight() : piece.getWidth();
        for (int i = 0; i < (int) span * 2; ++i)
        {
            const float off = rnd.nextFloat() * span;
            const float amp = 0.6f + rnd.nextFloat() * 2.2f;
            const float freq = 0.004f + rnd.nextFloat() * 0.012f;
            const float ph = rnd.nextFloat() * 6.28f;
            Path p;
            for (float t = 0.0f; t <= len; t += 6.0f)
            {
                const float d = off + amp * std::sin (t * freq + ph);
                const auto pt = horizontal ? Point<float> (piece.getX() + t, piece.getY() + d)
                                           : Point<float> (piece.getX() + d, piece.getY() + t);
                if (t == 0.0f) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            const bool darkLine = rnd.nextFloat() < 0.6f;
            g.setColour (darkLine ? Colour (0xff4a2a10).withAlpha (0.08f + rnd.nextFloat() * 0.16f)
                                  : Colour (0xfff0c080).withAlpha (0.05f + rnd.nextFloat() * 0.08f));
            g.strokePath (p, PathStrokeType (0.6f + rnd.nextFloat() * 1.2f));
        }
    };

    grain ({ all.getX(), all.getY(), all.getWidth(), (float) kWood }, true);
    grain ({ all.getX(), inner.getBottom(), all.getWidth(), (float) kWood }, true);
    grain ({ all.getX(), all.getY() + (float) kWood, (float) kWood, inner.getHeight() }, false);
    grain ({ inner.getRight(), all.getY() + (float) kWood, (float) kWood, inner.getHeight() }, false);

    // mitred corners
    g.setColour (Colour (0xff3a2210).withAlpha (0.35f));
    g.drawLine (all.getX(), all.getY(), inner.getX(), inner.getY(), 1.0f);
    g.drawLine (all.getRight(), all.getY(), inner.getRight(), inner.getY(), 1.0f);
    g.drawLine (all.getX(), all.getBottom(), inner.getX(), inner.getBottom(), 1.0f);
    g.drawLine (all.getRight(), all.getBottom(), inner.getRight(), inner.getBottom(), 1.0f);

    // edges
    g.setColour (Colour (0xfff2c58c).withAlpha (0.35f));
    g.drawRoundedRectangle (all.reduced (1.0f), 6.0f, 1.5f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.drawRect (inner.expanded (2.0f), 2.0f);
}

void Mateo1073AudioProcessorEditor::drawScrew (Graphics& g, Point<float> c)
{
    auto r = Rectangle<float> (11.0f, 11.0f).withCentre (c);
    g.setGradientFill (ColourGradient (Colour (0xffd9dee4), r.getX(), r.getY(), Colour (0xff6c7681), r.getRight(), r.getBottom(), false));
    g.fillEllipse (r);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawEllipse (r, 0.8f);
    g.drawLine (c.x - 3.5f, c.y + 1.5f, c.x + 3.5f, c.y - 1.5f, 1.4f);
}

void Mateo1073AudioProcessorEditor::paint (Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat());
}

void Mateo1073AudioProcessorEditor::paintStatic (Graphics& g)
{
    drawWood (g);

    // left panel
    auto lp = leftPanel.toFloat();
    g.setGradientFill (ColourGradient (Col::panelL1, lp.getX(), lp.getY(), Col::panelL2, lp.getX(), lp.getBottom(), false));
    g.fillRect (lp);
    g.setColour (Colours::white.withAlpha (0.06f));
    g.drawRect (lp.reduced (1.0f), 1.0f);

    // right panel (brushed steel look)
    auto rp = rightPanel.toFloat();
    g.setGradientFill (ColourGradient (Col::panelR1, rp.getX(), rp.getY(), Col::panelR2, rp.getRight(), rp.getBottom(), false));
    g.fillRect (rp);
    {
        Random rnd (73);
        for (int i = 0; i < 260; ++i)
        {
            const float yy = rp.getY() + rnd.nextFloat() * rp.getHeight();
            g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.025f + rnd.nextFloat() * 0.03f));
            g.drawHorizontalLine ((int) yy, rp.getX(), rp.getRight());
        }
    }
    g.setColour (Colours::black.withAlpha (0.45f));
    g.drawVerticalLine ((int) rp.getX(), rp.getY(), rp.getBottom());

    // fader inset well
    auto fw = Rectangle<float> (rp.getX() + 14.0f, fader.getY() - 14.0f, rp.getWidth() - 28.0f, (float) fader.getHeight() + 58.0f);
    g.setColour (Colours::black.withAlpha (0.12f));
    g.fillRoundedRectangle (fw, 8.0f);
    g.setColour (Colours::white.withAlpha (0.18f));
    g.drawRoundedRectangle (fw, 8.0f, 1.0f);

    // screws
    drawScrew (g, { lp.getX() + 14.0f, lp.getY() + 14.0f });
    drawScrew (g, { lp.getRight() - 14.0f, lp.getY() + 14.0f });
    drawScrew (g, { lp.getX() + 14.0f, lp.getBottom() - 14.0f });
    drawScrew (g, { lp.getRight() - 14.0f, lp.getBottom() - 14.0f });
    drawScrew (g, { rp.getCentreX(), rp.getY() + 14.0f });
    drawScrew (g, { rp.getCentreX(), rp.getBottom() - 14.0f });

    // title
    g.setFont (uiFont (26.0f));
    g.setColour (Col::ink);
    g.drawText ("MATEO", leftPanel.getX() + 32, leftPanel.getY() + 14, 110, 30, Justification::centredLeft);
    g.setColour (Col::red);
    g.drawText ("1073", leftPanel.getX() + 136, leftPanel.getY() + 14, 80, 30, Justification::centredLeft);
    g.setFont (uiFont (10.5f, false));
    g.setColour (Col::inkDim);
    g.drawText ("MIC PREAMP  /  EQUALIZER", leftPanel.getX() + 33, leftPanel.getY() + 40, 200, 14, Justification::centredLeft);

    // LINE / MIC captions around gain knob
    auto gk = gainKnob.getBounds();
    g.setFont (uiFont (11.0f));
    g.setColour (Col::inkDim);
    g.drawText ("LINE", gk.getX() - 6, gk.getBottom() - 14, 50, 14, Justification::centredLeft);
    g.setColour (Col::red.brighter (0.2f));
    g.drawText ("MIC", gk.getRight() - 44, gk.getBottom() - 14, 50, 14, Justification::centredRight);

    // separators
    g.setColour (Colours::black.withAlpha (0.25f));
    for (int yy : sepY)
        g.drawHorizontalLine (yy, lp.getX() + 20.0f, lp.getRight() - 20.0f);
    g.setColour (Colours::white.withAlpha (0.05f));
    for (int yy : sepY)
        g.drawHorizontalLine (yy + 1, lp.getX() + 20.0f, lp.getRight() - 20.0f);

    // captions
    for (auto& c : captions)
    {
        g.setFont (uiFont (11.5f));
        g.setColour (c.dark ? Col::inkDark : Col::ink);
        g.drawText (c.text, c.r, Justification::centred);
    }

    // fader scale
    const float marks[] = { 10.0f, 5.0f, 0.0f, -5.0f, -10.0f, -20.0f, -30.0f, -40.0f, -60.0f };
    g.setFont (uiFont (11.0f));
    for (auto m : marks)
    {
        const float yy = (float) fader.getY() + (float) fader.getPositionOfValue (m);
        const String t = m <= -59.0f ? String (CharPointer_UTF8 ("\xe2\x88\x9e")) : String ((int) std::abs (m));
        g.setColour (Col::inkDark.withAlpha (m > 0.0f ? 0.6f : 0.9f));
        g.drawText (t, fader.getX() - 26, (int) yy - 7, 22, 14, Justification::centredRight);
        g.drawText (t, fader.getRight() + 4, (int) yy - 7, 22, 14, Justification::centredLeft);
        g.setColour (Col::inkDark.withAlpha (0.35f));
        g.drawHorizontalLine ((int) yy, (float) fader.getX() + 6.0f, (float) fader.getX() + 14.0f);
        g.drawHorizontalLine ((int) yy, (float) fader.getRight() - 14.0f, (float) fader.getRight() - 6.0f);
    }
}

void Mateo1073AudioProcessorEditor::resized()
{
    captions.clear();
    auto inner = getLocalBounds().reduced (kWood);
    leftPanel  = inner.removeFromLeft (310);
    rightPanel = inner;

    auto addCaption = [this] (Rectangle<int> r, const String& t, bool dark) { captions.push_back ({ r, t, dark }); };

    // ---------------- left panel ----------------
    auto l = leftPanel.reduced (14, 8);
    l.removeFromTop (50);                                   // title

    auto gainRow = l.removeFromTop (170);
    gainKnob.setBounds (gainRow.withSizeKeepingCentre (166, 166));

    auto knobPair = [&] (Rectangle<int> row, Slider& a, const String& ca, Slider& b, const String& cb)
    {
        auto capRow = row.removeFromTop (16);
        auto la = row.removeFromLeft (row.getWidth() / 2);
        a.setBounds (la.withSizeKeepingCentre (122, 122));
        b.setBounds (row.withSizeKeepingCentre (122, 122));
        addCaption (capRow.removeFromLeft (capRow.getWidth() / 2), ca, false);
        addCaption (capRow, cb, false);
    };

    sepY.clear();
    sepY.push_back (l.getY() + 4);   l.removeFromTop (10);
    knobPair (l.removeFromTop (136), hfKnob, "HIGH 12 kHz", hpfKnob, "HIGH PASS Hz");
    sepY.push_back (l.getY() + 2);   l.removeFromTop (8);
    knobPair (l.removeFromTop (136), midFreqKnob, "MID kHz", midGainKnob, "MID dB");
    sepY.push_back (l.getY() + 2);   l.removeFromTop (8);
    knobPair (l.removeFromTop (136), lfFreqKnob, "LOW Hz", lfGainKnob, "LOW dB");

    auto btnRow = l.removeFromTop (44).withSizeKeepingCentre (230, 32);
    eql.setBounds (btnRow.removeFromLeft (108));
    phase.setBounds (btnRow.removeFromRight (108));

    // ---------------- right panel ----------------
    auto r = rightPanel.reduced (10, 26);

    auto zRow = r.removeFromTop (48);
    addCaption (zRow.removeFromTop (18), "MIC Z", true);
    micZ.setBounds (zRow.withSizeKeepingCentre (130, 26));

    auto padRow = r.removeFromTop (48);
    addCaption (padRow.removeFromTop (18), "PAD", true);
    pad.setBounds (padRow.withSizeKeepingCentre (130, 26));

    auto pwrRow = r.removeFromBottom (48);
    addCaption (pwrRow.removeFromTop (18), "POWER", true);
    power.setBounds (pwrRow.withSizeKeepingCentre (130, 26));

    r.removeFromBottom (4);
    auto outRow = r.removeFromBottom (140);
    addCaption (outRow.removeFromTop (16), "OUTPUT", true);
    outKnob.setBounds (outRow.withSizeKeepingCentre (122, 122));

    r.removeFromTop (30);
    r.removeFromBottom (12);
    auto valueRow = r.removeFromBottom (22);
    faderValue.setBounds (valueRow.withSizeKeepingCentre (76, 20));
    r.removeFromBottom (14);

    const int cx = r.getCentreX();
    fader.setBounds (cx - 28, r.getY(), 56, r.getHeight());
    vu.setBounds (r.getRight() - 16, r.getY() + 2, 14, r.getHeight() - 4);

    // render the static background once (2x for sharp HiDPI)
    background = Image (Image::ARGB, getWidth() * 2, getHeight() * 2, true);
    Graphics bg (background);
    bg.addTransform (AffineTransform::scale (2.0f));
    paintStatic (bg);
    repaint();
}
