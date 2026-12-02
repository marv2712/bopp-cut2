#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace bopp
{
    inline const juce::Colour pink      { 0xffFF2FB9 };
    inline const juce::Colour pinkLight { 0xffFF7AD9 };
    inline const juce::Colour cyan      { 0xff00F0FF };
    inline const juce::Colour white     { 0xffFFFFFF };   // ersetzt das frühere Neongrün
    inline const juce::Colour deep      { 0xff12001F };
    inline const juce::Colour plum      { 0xff2A0036 };
    inline const juce::Colour cream     { 0xffFFF3FB };

    // Fette, moderne Schrift (eigene TTF aus Resources/BoppFont.ttf oder fetteste installierte)
    juce::Font boldFont (float height);

    // Text mit schwarzer Umrandung, extra fett, optional mit farbigem Glow
    void drawOutlinedText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                           float fontHeight, juce::Colour fill, float outlineWidth,
                           juce::Justification justification = juce::Justification::centred,
                           juce::Colour glow = juce::Colours::transparentBlack, float glowWidth = 0.f);
}

//==============================================================================
// Realistische Hardware-Optik: Alu-Drehknöpfe mit Rändelung, Gummi-Taster, LCD-Display
class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getPopupMenuFont() override;
};

//==============================================================================
// Der "Mund" des Monsters = Kurven-Editor, die Zähne zeigen die Cuts
class MouthComponent : public juce::Component
{
public:
    explicit MouthComponent (BoppCutAudioProcessor&);

    void setPoints (std::vector<CurvePoint> newPoints);
    void syncFromProcessor(); // übernimmt Kurven, die der Host (Projekt laden) gesetzt hat

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> plotArea() const;
    juce::Point<float> toScreen (float x, float y) const;
    juce::Point<float> toNorm (juce::Point<float> p) const;
    int hitPoint (juce::Point<float> p) const;
    int hitBend (juce::Point<float> p) const;
    juce::Point<float> bendHandlePos (int segment) const;
    bool segmentHasHandle (int segment) const;
    void commit();

    BoppCutAudioProcessor& proc;
    std::vector<CurvePoint> pts;

    enum class Drag { none, point, bend };
    Drag drag = Drag::none;
    int dragIndex = -1;
    int hoverPoint = -1;
    int hoverBend = -1;
    float startBend = 0.f;
    int seenVersion = -1;
};

//==============================================================================
class BoppCutAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit BoppCutAudioProcessorEditor (BoppCutAudioProcessor&);
    ~BoppCutAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void buildBackdrop();
    void applyPreset (int index);
    void stepPreset (int delta);

    BoppCutAudioProcessor& proc;
    NeonLookAndFeel laf;
    MouthComponent mouth;
    juce::Image backdrop;   // Monster, Hintergrund und Bedienplatte (einmal gerendert)

    juce::Slider depthSlider, phaseSlider, smoothSlider;
    juce::ComboBox rateBox, presetBox;
    juce::TextButton prevButton { "PREV" }, nextButton { "NEXT" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> depthA, phaseA, smoothA;
    std::unique_ptr<ComboAttachment> rateA;

    // Augen-Animation
    juce::Point<float> pupilOff[2];
    float blink = 0.f;
    int blinkDir = 0;
    int framesToBlink = 90;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoppCutAudioProcessorEditor)
};
