#pragma once

#include <JuceHeader.h>
#include <functional>

namespace sm4
{

class TopBar : public juce::Component
{
public:
    TopBar();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setSelectedPresetIndex(int idx);
    void setFreezeState(bool frozen);
    void setSourceMode(bool sampleMode, const juce::String& sampleName);
    void setBpmAndSync(float bpm, bool hostPlaying);

    std::function<void(int)> onPresetChanged;
    std::function<void()> onRerollClicked;
    std::function<void(bool)> onFreezeToggled;
    std::function<void()> onToggleSourceMode;
    std::function<void()> onLoadSampleClicked;

private:
    juce::ComboBox presetBox;
    juce::TextButton rerollButton { "Re-roll / Live" };
    juce::TextButton freezeButton { "Freeze" };
    juce::TextButton sourceButton { "Live Input" };
    juce::TextButton loadSampleButton { "Load" };

    float displayBpm = 92.0f;
    bool isHostPlaying = false;
    bool isSampleMode = false;
    juce::String loadedSampleName;
};

} // namespace sm4
