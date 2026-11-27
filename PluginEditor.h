#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace Col
{
    const juce::Colour panelL1  { 0xff485869 };   // slate grey-blue
    const juce::Colour panelL2  { 0xff37444f };
    const juce::Colour panelR1  { 0xff7d8c9b };   // lighter steel grey-blue
    const juce::Colour panelR2  { 0xff677686 };
    const juce::Colour ink      { 0xffe9eef3 };
    const juce::Colour inkDim   { 0xffb3c0cc };
    const juce::Colour inkDark  { 0xff1f2830 };
    const juce::Colour well     { 0xff1b222a };
    const juce::Colour red      { 0xffe2574c };
    const juce::Colour ice      { 0xff86c8ff };
    const juce::Colour amber    { 0xfff2c46d };
    const juce::Colour blue     { 0xff5a9cff };
    const juce::Colour white    { 0xffeef2f6 };
}

//==============================================================================
class Mateo73LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Mateo73LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    juce::Font getSliderPopupFont (juce::Slider&) override;
    int getSliderPopupPlacement (juce::Slider&) override;
};

//==============================================================================
/** Pill-shaped two-position switch with a label on each side. */
class SwitchToggle : public juce::ToggleButton
{
public:
    SwitchToggle (juce::String offText, juce::String onText) : off (std::move (offText)), on (std::move (onText)) {}
    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    juce::String off, on;
};

/** Rounded push button with an LED. */
class LedButton : public juce::ToggleButton
{
public:
    explicit LedButton (const juce::String& t) : juce::ToggleButton (t) {}
    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;
};

class VuMeter : public juce::Component
{
public:
    void setLevels (float l, float r) { lvl[0] = l; lvl[1] = r; repaint(); }
    void paint (juce::Graphics&) override;

private:
    float lvl[2] { 0.0f, 0.0f };
};

//==============================================================================
class Mateo1073AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Mateo1073AudioProcessorEditor (Mateo1073AudioProcessor&);
    ~Mateo1073AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, const char* paramId, juce::Colour accent,
                    const juce::String& labels, bool bipolar);
    void drawWood (juce::Graphics&);
    void paintStatic (juce::Graphics&);
    juce::Image background;
    void drawScrew (juce::Graphics&, juce::Point<float>);

    Mateo1073AudioProcessor& proc;
    Mateo73LookAndFeel lnf;

    juce::Slider gainKnob, hfKnob, hpfKnob, midFreqKnob, midGainKnob, lfFreqKnob, lfGainKnob, outKnob, fader;
    SwitchToggle micZ { "LO", "HI" }, pad { "0", "-20" }, power { "OFF", "ON" };
    LedButton eql { "EQL" }, phase { "PHASE" };
    VuMeter vu;
    juce::Label faderValue;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt;

    juce::Rectangle<int> leftPanel, rightPanel;
    struct Caption { juce::Rectangle<int> r; juce::String text; bool dark; };
    std::vector<Caption> captions;
    std::vector<int> sepY;

    float shown[2] { 0.0f, 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Mateo1073AudioProcessorEditor)
};
