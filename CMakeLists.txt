cmake_minimum_required(VERSION 3.22)
project(StinkySound VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(StinkySound
    COMPANY_NAME "StinkyAudio"
    PLUGIN_MANUFACTURER_CODE Stnk
    PLUGIN_CODE Stk1
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "StinkySound"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES Fx Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect)

juce_generate_juce_header(StinkySound)

target_sources(StinkySound PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/StinkyLookAndFeel.h
    Source/DSP.h)

# Opcional: se você criar Assets/background.png, knobs etc., descomente:
# juce_add_binary_data(StinkyAssets SOURCES Assets/background.png)
# target_link_libraries(StinkySound PRIVATE StinkyAssets)

target_compile_definitions(StinkySound PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(StinkySound
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
