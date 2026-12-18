cmake_minimum_required(VERSION 3.22)
project(Trinity VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
# JUCE 6.1.6 keeps Windows 7/8 compatibility for the VST3 build
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 6.1.6 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Trinity
    COMPANY_NAME "Trinity Audio"
    PLUGIN_MANUFACTURER_CODE Trnt
    PLUGIN_CODE Tr1n
    FORMATS VST3
    PRODUCT_NAME "Trinity"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(Trinity)

target_sources(Trinity PRIVATE
    Source/Params.cpp Source/SampleLibrary.cpp Source/Presets.cpp Source/UniverseXPresets.cpp Source/UniverseGenerator.cpp Source/UniverseSources.cpp
    Source/PluginProcessor.cpp Source/SkinRenderer.cpp Source/PluginEditor.cpp)

target_compile_definitions(Trinity PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1 JUCE_STRICT_REFCOUNTEDPOINTER=1)

target_link_libraries(Trinity PRIVATE
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
