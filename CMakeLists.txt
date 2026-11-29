cmake_minimum_required(VERSION 3.22)
project(SimpleVerb VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SimpleVerb
    COMPANY_NAME "YourName"
    PLUGIN_MANUFACTURER_CODE Yrnm
    PLUGIN_CODE Sver
    FORMATS VST3
    PRODUCT_NAME "SimpleVerb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES Fx Reverb)

target_sources(SimpleVerb PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/Equalizer.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/EqGraph.h
    Source/Presets.h
    Source/Shapes.h)

target_compile_definitions(SimpleVerb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SimpleVerb PRIVATE
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
