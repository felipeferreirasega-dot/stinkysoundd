#pragma once
#include <JuceHeader.h>
#include "DSP.h"

class StinkyProcessor : public juce::AudioProcessor
{
public:
    StinkyProcessor();
    ~StinkyProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock; // habilita processamento double (JUCE converte p/ float)

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "StinkySound"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default Preset"; }
    void changeProgramName (int, const juce::String&) override {}

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Presets
    juce::File getPresetDir() const;
    juce::StringArray getPresetNames() const;
    void loadPreset (const juce::String& name);
    bool savePreset (const juce::String& name);
    juce::String currentPreset { "Default Preset" };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

private:
    std::atomic<float> *pInput, *pGate, *pBlend, *pOutput, *pChaos, *pPanic,
                       *pSpeed, *pRise, *pPitch, *pOct1, *pOct2;
    juce::AudioParameterBool* bypassParam = nullptr;

    juce::SmoothedValue<float> inSm, outSm, blendSm;
    std::vector<float> inG, outG, blendV;
    stinky::Channel chans[2];
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StinkyProcessor)
};
