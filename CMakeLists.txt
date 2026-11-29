cmake_minimum_required(VERSION 3.22)

# Windows: link the C++ runtime into the plugin, so it loads in FL Studio on any PC
# without the Visual C++ Redistributable being installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# macOS: one plugin for Apple Silicon and Intel Macs, macOS 10.13 and newer.
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

project(TarPit VERSION 1.0.0)

# Copies the finished plugin to the system VST3 folder after each build
# (C:\Program Files\Common Files\VST3 on Windows, needs administrator rights).
# Turn it off with -DTARPIT_COPY_AFTER_BUILD=OFF and copy "TAR PIT.vst3" yourself.
option(TARPIT_COPY_AFTER_BUILD "Copy the VST3 to the system plugin folder after building" ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TarPit
    COMPANY_NAME "V/O/I/D"
    BUNDLE_ID com.void.tarpit
    PLUGIN_MANUFACTURER_CODE Void
    PLUGIN_CODE Tpit
    FORMATS VST3
    PRODUCT_NAME "TAR PIT"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD ${TARPIT_COPY_AFTER_BUILD}
    VST3_CATEGORIES Fx Reverb)

target_sources(TarPit PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/Equalizer.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/EqGraph.h
    Source/Presets.h
    Source/Shapes.h)

target_compile_definitions(TarPit PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TarPit PRIVATE
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
