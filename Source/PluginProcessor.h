#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Dsp.h"

// VoxTube - vocal channel strip:
// input trim -> low cut -> [EQ pre] -> de-esser -> compressor (parallel mix) -> [EQ post]
// -> tube saturation -> output trim. Zero latency.
class VoxTubeProcessor : public juce::AudioProcessor
{
public:
    VoxTubeProcessor();
    ~VoxTubeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VoxTube"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Read by the GUI: RMS levels in dBFS (300 ms integration) and gain reduction in dB.
    std::atomic<float> meterIn { -60.0f }, meterOut { -60.0f }, meterGr { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<float>* prm (const char* id) const { return apvts.getRawParameterValue (id); }

    float eqProcess (int c, float x) noexcept
    {
        x = eqLfBoost[c].process (x);
        x = eqLfAtten[c].process (x);
        x = eqMid[c].process (x);
        x = eqHf[c].process (x);
        return eqHfAtten[c].process (x);
    }

    float saturate (int c, float x) noexcept;

    // parameters
    std::atomic<float> *pInGain, *pLowCut, *pDsFreq, *pDsAmt, *pThresh, *pRatio, *pAttack, *pRelease,
                       *pCMode, *pGain, *pAuto, *pMix, *pScHpf, *pEqPost, *pLfFreq, *pLfBoost, *pLfAtten,
                       *pMidFreq, *pMidGain, *pHfFreq, *pHfBoost, *pHfBw, *pAttFreq, *pHfAtten,
                       *pDrive, *pChar, *pOutGain;

    double sr = 44100.0;
    int currentProgram = 0;

    // filters (index = channel)
    vt::Biquad lowCutF[2], scHp[2], dsBand[2];
    vt::Biquad eqLfBoost[2], eqLfAtten[2], eqMid[2], eqHf[2], eqHfAtten[2];

    // compressor state
    float detPow = 0.0f, grFast = 0.0f, grSlow = 0.0f, memory = 0.0f;
    float memUpCoef = 0.0f, memDownCoef = 0.0f;
    // de-esser state
    float dsPow = 0.0f, dsGr = 0.0f;
    // meters
    float inPow = 0.0f, outPow = 0.0f;
    // saturation state (ADAA) and DC blocker
    float satX1[2] = { 0.0f, 0.0f };
    double satF1[2] = { 0.0, 0.0 };
    float dcX1[2] = { 0.0f, 0.0f }, dcY1[2] = { 0.0f, 0.0f };
    float satK = 1.0f, satB = 0.0f, satTanhB = 0.0f, satScale = 1.0f, dcR = 0.997f;

    juce::SmoothedValue<float> inGainSm, outGainSm, makeupSm, mixSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxTubeProcessor)
};
