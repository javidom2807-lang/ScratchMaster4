#pragma once

#include <JuceHeader.h>
#include <array>

namespace sm4::params
{

inline constexpr const char* kIntensity     = "intensity";
inline constexpr const char* kHumanize      = "humanize";
inline constexpr const char* kCutSharpness  = "cutSharpness";
inline constexpr const char* kStyle         = "style";
inline constexpr const char* kVinylSpeed    = "vinylSpeed";
inline constexpr const char* kInertia       = "inertia";
inline constexpr const char* kFreeze        = "freeze";
inline constexpr const char* kCrossfader    = "crossfader";
inline constexpr const char* kManualFader   = "manualFader";
inline constexpr const char* kSourceMode    = "sourceMode";
inline constexpr const char* kPhraseBars    = "phraseBars";

struct FactoryPreset
{
    const char* name;
    float intensity;     // 0..100
    float humanize;      // 0..100
    float cutSharpness;  // 0..100
    int style;           // 0..3
    float vinylSpeed;    // 0.5..1.8
    float inertia;       // 0..100
    int phraseBars;      // 0->1bar, 1->2bar, 2->4bar
};

inline constexpr std::array<FactoryPreset, 6> kFactoryPresets {{
    { "Default Hip-Hop Battle", 75.0f, 82.0f, 65.0f, 2, 1.00f, 48.0f, 1 },
    { "90s Boom Bap Pocket",    52.0f, 90.0f, 54.0f, 0, 0.92f, 62.0f, 1 },
    { "West Coast Rap Groove",  64.0f, 76.0f, 60.0f, 1, 1.04f, 52.0f, 2 },
    { "DMC Rapid Flare Fury",   94.0f, 58.0f, 96.0f, 2, 1.18f, 24.0f, 1 },
    { "Late Night Street Cuts", 68.0f, 88.0f, 78.0f, 3, 0.96f, 44.0f, 2 },
    { "Heavy Drags & Spinback", 45.0f, 95.0f, 48.0f, 0, 0.85f, 78.0f, 0 }
}};

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kIntensity, 1 }, "Intensity",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 75.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kHumanize, 1 }, "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 82.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kCutSharpness, 1 }, "Cut Sharpness",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 65.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { kStyle, 1 }, "Style",
        juce::StringArray { "Boom Bap", "Rap Groove", "Battle Agg.", "Street Cuts" }, 2));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kVinylSpeed, 1 }, "Vinyl Speed",
        juce::NormalisableRange<float>(0.50f, 1.80f, 0.01f), 1.00f,
        juce::AudioParameterFloatAttributes().withLabel("x")));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kInertia, 1 }, "Inertia",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 48.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { kFreeze, 1 }, "Freeze", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { kCrossfader, 1 }, "X-Fader",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { kManualFader, 1 }, "Manual Fader", false));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { kSourceMode, 1 }, "Source Mode",
        juce::StringArray { "Live Input", "Sample" }, 0));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { kPhraseBars, 1 }, "Phrase Bars",
        juce::StringArray { "1 Bar", "2 Bars", "4 Bars" }, 1));

    return { p.begin(), p.end() };
}

} // namespace sm4::params
