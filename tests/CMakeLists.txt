# TAR PIT tests (optional; not needed to build or use the plugin).
# Builds a console program that
#   1. runs the reverb engine directly through a series of stress tests, and
#   2. loads the built SimpleVerb.vst3 like a host (FL Studio) would and checks it.
#
#   cmake -S tests -B build-tests -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build-tests
#   build-tests/TarPitTests_artefacts/Debug/TarPitTests  <path to SimpleVerb.vst3>
cmake_minimum_required(VERSION 3.22)
project(TarPitTests VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_console_app(TarPitTests PRODUCT_NAME "TarPitTests")

target_sources(TarPitTests PRIVATE
    TarPitTests.cpp
    ../Source/PluginProcessor.cpp
    ../Source/PluginEditor.cpp)

target_include_directories(TarPitTests PRIVATE ../Source)

target_compile_definitions(TarPitTests PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_MODAL_LOOPS_PERMITTED=1)

target_link_libraries(TarPitTests PRIVATE
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
