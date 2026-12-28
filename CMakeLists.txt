cmake_minimum_required(VERSION 3.22)

project(ScratchMaster4 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fetch JUCE 8 cleanly (no submodules required)
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

# Embedded DJ cartoon layered artwork
juce_add_binary_data(ScratchMaster4Assets
    NAMESPACE BinaryData
    SOURCES
        Assets/dj_backdrop.png
        Assets/dj_body_head.png
        Assets/dj_deck_fg.png
        Assets/dj_hand_vinyl.png
        Assets/dj_hand_fader.png
)

# VST3-only plugin target for Fender Studio Pro
juce_add_plugin(ScratchMaster4
    COMPANY_NAME "ScratchMaster Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Scm4
    PLUGIN_CODE Sm4x
    FORMATS VST3
    PRODUCT_NAME "ScratchMaster4"
    BUNDLE_ID "com.scratchmasteraudio.scratchmaster4"
    VST3_CATEGORIES Fx Modulation
    MICROPHONE_PERMISSION_ENABLED FALSE
)

juce_generate_juce_header(ScratchMaster4)

target_sources(ScratchMaster4
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Core/Parameters.h
        Source/Core/FastRandom.h
        Source/Core/ScratchTypes.h
        Source/Core/PhraseDoubleBuffer.h
        Source/Core/SharedTelemetry.h
        Source/DSP/CircularAudioBuffer.cpp
        Source/DSP/CircularAudioBuffer.h
        Source/DSP/SamplePlayer.cpp
        Source/DSP/SamplePlayer.h
        Source/DSP/PlatterPhysics.cpp
        Source/DSP/PlatterPhysics.h
        Source/DSP/Crossfader.cpp
        Source/DSP/Crossfader.h
        Source/DSP/ScratchEngine.cpp
        Source/DSP/ScratchEngine.h
        Source/Generative/Humanizer.cpp
        Source/Generative/Humanizer.h
        Source/Generative/StyleMatrices.h
        Source/Generative/MarkovPhraseGenerator.cpp
        Source/Generative/MarkovPhraseGenerator.h
        Source/UI/Theme.h
        Source/UI/ScratchLookAndFeel.cpp
        Source/UI/ScratchLookAndFeel.h
        Source/UI/TopBar.cpp
        Source/UI/TopBar.h
        Source/UI/GlowKnob.cpp
        Source/UI/GlowKnob.h
        Source/UI/StyleSelector.cpp
        Source/UI/StyleSelector.h
        Source/UI/CrossfaderSlider.cpp
        Source/UI/CrossfaderSlider.h
        Source/UI/ScratchVisualizer.cpp
        Source/UI/ScratchVisualizer.h
        Source/UI/DJCharacterView.cpp
        Source/UI/DJCharacterView.h
)

target_include_directories(ScratchMaster4
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(ScratchMaster4
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        NOMINMAX
)

if(MSVC)
    target_compile_options(ScratchMaster4 PRIVATE /utf-8 /permissive- /bigobj)
endif()

target_link_libraries(ScratchMaster4
    PRIVATE
        ScratchMaster4Assets
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
