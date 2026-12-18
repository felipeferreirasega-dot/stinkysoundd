#pragma once
#include "PluginProcessor.h"
#include "StinkyLookAndFeel.h"

class StinkyEditor : public juce::AudioProcessorEditor
{
public:
    explicit StinkyEditor (StinkyProcessor&);
    ~StinkyEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::String label;
        juce::Rectangle<int> base;      // caixa em coordenadas base (400x600), inclui os ticks
        bool bigLabel = false;
        std::unique_ptr<SA> att;
    };

    void addKnob (int idx, const char* id, const char* label, juce::Rectangle<int> base, bool big = false);
    void buildBackground();
    void refreshPresets (const juce::String& select);
    void stepPreset (int delta);
    void promptSave();

    static constexpr int baseW = 400, baseH = 600;

    StinkyProcessor& proc;
    StinkyLookAndFeel laf;
    std::array<Knob, 9> knobs;

    juce::ToggleButton oct1, oct2, bypass;
    std::unique_ptr<BA> oct1Att, oct2Att, bypassAtt;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "S" };
    juce::Image bg;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StinkyEditor)
};
