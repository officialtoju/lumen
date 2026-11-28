cmake_minimum_required(VERSION 3.22)

# Must be set before project(): universal (Apple Silicon + Intel) Mac binaries.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")

project(Velvet VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# Optional: Pro Tools (AAX). Needs the Avid AAX SDK (free Avid developer account).
#   cmake -B build -DAAX_SDK_PATH=/path/to/aax-sdk
set(VELVET_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND VELVET_FORMATS AU)
endif()
if(AAX_SDK_PATH)
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND VELVET_FORMATS AAX)
endif()

juce_add_plugin(Velvet
    COMPANY_NAME "Velvet Audio"
    PLUGIN_MANUFACTURER_CODE Vlvt
    PLUGIN_CODE Vl01
    FORMATS ${VELVET_FORMATS}
    PRODUCT_NAME "Velvet"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    AAX_CATEGORY AAX_ePlugInCategory_SWGenerators)

target_sources(Velvet PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp)

target_compile_definitions(Velvet PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Velvet
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
