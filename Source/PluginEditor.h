#pragma once

#include "PluginProcessor.h"
#include <functional>
#include <memory>
#include <vector>

// Black fluted knobs with a white pointer and tick dots.
class VoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
};

// Knob + captions (min/max text, title, current value), bound to one parameter.
class KnobCell : public juce::Component
{
public:
    KnobCell (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
              const juce::String& title, const juce::String& minText, const juce::String& maxText,
              std::function<juce::String (double)> formatter = nullptr);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Slider slider;
    juce::String title, minText, maxText;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Bat-handle style 2- or 3-position switch bound to a choice/bool parameter. Click cycles.
class BatSwitch : public juce::Component
{
public:
    BatSwitch (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
               const juce::String& title, const juce::StringArray& positionLabels);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::String title;
    juce::StringArray labels;
    int count = 2;
    int pos = 0;
    juce::RangedAudioParameter* param = nullptr;
    juce::ParameterAttachment attachment;
};

// Analogue-style VU meter. Modes: 0 input, 1 gain reduction, 2 output.
class VuMeter : public juce::Component
{
public:
    static float vuNorm (float vuDb) noexcept;

    void setMode (int m) { mode = m; }
    void setTargetNorm (float n) { target = n; }
    void tick();
    void paint (juce::Graphics&) override;

private:
    int mode = 1;
    float target = 0.0f, needle = 0.0f;
};

class VoxTubeEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit VoxTubeEditor (VoxTubeProcessor&);
    ~VoxTubeEditor() override;

    void paint (juce::Graphics&) override;

private:
    struct Section { juce::Rectangle<int> box; juce::String title; };

    void timerCallback() override;
    void addKnob (const char* id, const char* title, const char* mn, const char* mx, int x, int y,
                  std::function<juce::String (double)> fmt = nullptr);
    void addSwitch (const char* id, const char* title, const juce::StringArray& labels, int x, int y);
    void paintLamp (juce::Graphics&, juce::Rectangle<float>) const;

    VoxTubeProcessor& processor;
    VoxLookAndFeel lnf;

    std::vector<std::unique_ptr<juce::Component>> cells;
    std::vector<Section> sections;
    std::vector<std::pair<juce::Point<int>, juce::String>> captions;
    VuMeter vu;
    juce::Rectangle<int> lampBounds;
    float lampLevel = 0.3f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxTubeEditor)
};
