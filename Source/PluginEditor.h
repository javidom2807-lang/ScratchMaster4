#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/ScratchLookAndFeel.h"
#include "UI/TopBar.h"
#include "UI/DJCharacterView.h"
#include "UI/GlowKnob.h"
#include "UI/StyleSelector.h"
#include "UI/CrossfaderSlider.h"
#include "UI/ScratchVisualizer.h"

class ScratchMaster4AudioProcessorEditor : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit ScratchMaster4AudioProcessorEditor(ScratchMaster4AudioProcessor&);
    ~ScratchMaster4AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void openSampleChooser();

    ScratchMaster4AudioProcessor& audioProcessor;
    sm4::ScratchLookAndFeel lookAndFeel;

    sm4::TopBar topBar;
    sm4::DJCharacterView djView;

    sm4::GlowKnob intensityKnob;
    sm4::GlowKnob humanizeKnob;
    sm4::GlowKnob cutSharpnessKnob;
    sm4::StyleSelector styleSelector;
    sm4::CrossfaderSlider crossfaderSlider;
    sm4::GlowKnob vinylSpeedKnob;
    sm4::GlowKnob inertiaKnob;
    sm4::ScratchVisualizer visualizer;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> intensityAttach;
    std::unique_ptr<SliderAttachment> humanizeAttach;
    std::unique_ptr<SliderAttachment> cutSharpnessAttach;
    std::unique_ptr<SliderAttachment> vinylSpeedAttach;
    std::unique_ptr<SliderAttachment> inertiaAttach;

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ScratchMaster4AudioProcessorEditor)
};
