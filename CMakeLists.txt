cmake_minimum_required(VERSION 3.22)

# Must be set before project(): universal (Apple Silicon + Intel) Mac binaries.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")

project(Lumen VERSION 1.4.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LUMEN_BUILD_RENDER "Build the headless render/audio check tool" OFF)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# Optional: Pro Tools (AAX). Needs the Avid AAX SDK (free Avid developer account).
#   cmake -B build -DAAX_SDK_PATH=/path/to/aax-sdk
set(LUMEN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND LUMEN_FORMATS AU)
endif()
if(AAX_SDK_PATH)
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND LUMEN_FORMATS AAX)
endif()

set(LUMEN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp)

juce_add_plugin(Lumen
    COMPANY_NAME "Lumen Audio"
    PLUGIN_MANUFACTURER_CODE Lumn
    PLUGIN_CODE Lm01
    FORMATS ${LUMEN_FORMATS}
    PRODUCT_NAME "Lumen"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    AAX_CATEGORY AAX_ePlugInCategory_SWGenerators)

target_sources(Lumen PRIVATE ${LUMEN_SOURCES})

target_compile_definitions(Lumen PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Lumen
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(LUMEN_BUILD_RENDER)
    juce_add_console_app(LumenRender PRODUCT_NAME "LumenRender")
    target_sources(LumenRender PRIVATE Tools/RenderCheck.cpp ${LUMEN_SOURCES})
    target_compile_definitions(LumenRender PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(LumenRender
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
