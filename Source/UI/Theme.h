#pragma once

#include <JuceHeader.h>

namespace sm4::theme
{

inline const juce::Colour bgDark        { 0xff111518 };
inline const juce::Colour bgPanel       { 0xff161b20 };
inline const juce::Colour bgControl     { 0xff1d2329 };
inline const juce::Colour bgScope       { 0xff0c1014 };
inline const juce::Colour borderSubtle  { 0xff272f37 };
inline const juce::Colour borderBright  { 0xff36414c };

inline const juce::Colour cyan          { 0xff00e5ff };
inline const juce::Colour cyanDim       { 0xff007a8a };
inline const juce::Colour amber         { 0xffffb020 };
inline const juce::Colour purple        { 0xffb44cff };
inline const juce::Colour purpleDim     { 0xff5a2880 };

inline const juce::Colour textPrimary   { 0xfff0f4f8 };
inline const juce::Colour textSecondary { 0xff9aa6b2 };
inline const juce::Colour textMuted     { 0xff5e6a75 };

inline const juce::Colour knobCapTop    { 0xff343c44 };
inline const juce::Colour knobCapBot    { 0xff181d22 };

inline juce::Font makeFont(float height, bool bold = false, bool italic = false)
{
    int style = juce::Font::plain;
    if (bold) style |= juce::Font::bold;
    if (italic) style |= juce::Font::italic;
    return juce::Font(juce::FontOptions(height, style));
}

} // namespace sm4::theme
