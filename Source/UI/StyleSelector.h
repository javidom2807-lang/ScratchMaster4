#pragma once

#include <JuceHeader.h>
#include "../Core/ScratchTypes.h"
#include <array>
#include <functional>

namespace sm4
{

class StyleSelector : public juce::Component
{
public:
    StyleSelector();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setSelectedStyle(int styleIndex);
    void setActivityLevel(float rms, float faderVal);

    std::function<void(int)> onStyleChanged;

private:
    std::array<juce::TextButton, kNumStyles> styleButtons;
    int selectedStyle = 2;
    float rmsLevel = 0.0f;
    float faderLevel = 0.0f;
};

} // namespace sm4
