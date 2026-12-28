#pragma once

#include <JuceHeader.h>
#include "Core/Parameters.h"
#include "Core/PhraseDoubleBuffer.h"
#include "Core/SharedTelemetry.h"
#include "DSP/SamplePlayer.h"
#include "DSP/ScratchEngine.h"
#include "Generative/MarkovPhraseGenerator.h"

class ScratchMaster4AudioProcessor : public juce::AudioProcessor,
                                     private juce::Timer
{
public:
    ScratchMaster4AudioProcessor();
    ~ScratchMaster4AudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ── Public interface for Editor ──
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const sm4::SharedTelemetry& getTelemetry() const noexcept { return telemetry; }
    const sm4::PhraseDoubleBuffer& getPhraseBuffer() const noexcept { return phraseBuffer; }

    void triggerReroll(bool swapImmediately = true);
    void applyFactoryPreset(int presetIndex);
    bool loadSampleFile(const juce::File& file);
    void toggleSourceMode();
    void setManualFader(float value, bool manualActive);

    bool isSampleModeActive() const noexcept;
    juce::String getLoadedSampleName() const;
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex; }

private:
    void timerCallback() override;
    void generateIntoInactiveSlot(bool swapImmediately);
    int getNumBarsFromParam() const noexcept;

    juce::AudioProcessorValueTreeState apvts;

    sm4::PhraseDoubleBuffer phraseBuffer;
    sm4::SharedTelemetry telemetry;
    sm4::SamplePlayer samplePlayer;
    sm4::ScratchEngine scratchEngine;
    sm4::MarkovPhraseGenerator phraseGenerator;

    // Cached raw atomic APVTS parameter pointers for zero-lookup processBlock
    std::atomic<float>* pIntensity = nullptr;
    std::atomic<float>* pHumanize = nullptr;
    std::atomic<float>* pCutSharpness = nullptr;
    std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pVinylSpeed = nullptr;
    std::atomic<float>* pInertia = nullptr;
    std::atomic<float>* pFreeze = nullptr;
    std::atomic<float>* pCrossfader = nullptr;
    std::atomic<float>* pManualFader = nullptr;
    std::atomic<float>* pSourceMode = nullptr;
    std::atomic<float>* pPhraseBars = nullptr;

    std::atomic<double> lastKnownBpm { 92.0 };
    std::atomic<uint64_t> rerollNonce { 1 };
    int currentPresetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScratchMaster4AudioProcessor)
};
