cmake_minimum_required(VERSION 3.22)

# Must be set before project(): universal (Apple Silicon + Intel) Mac binaries.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")

project(Lumen VERSION 1.9.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(LUMEN_BUILD_RENDER "Build the headless render/audio check tool" OFF)
# Licence keys: OFF = Lumen works without a key (default). ON = Lumen needs a key (2 computers per key).
option(LUMEN_LICENSING "Require a licence key to use Lumen" OFF)
set(LUMEN_LICENSE_URL "" CACHE STRING "Base URL of the licence server (see licensing/README.md)")
set(LUMEN_PURCHASE_URL "https://buy.stripe.com/00weVecaK02fdpM41q6Ri03" CACHE STRING "Where the plugin sends people to buy a licence")
if(LUMEN_LICENSING AND LUMEN_LICENSE_URL STREQUAL "")
    message(WARNING "LUMEN_LICENSING is ON but LUMEN_LICENSE_URL is empty: activation will always fail.")
endif()
# Free trial build: a small set of presets, its own plugin identity ("Lumen Trial"), no licence key.
option(LUMEN_TRIAL "Build the free trial version of Lumen" OFF)
if(LUMEN_TRIAL AND LUMEN_LICENSING)
    message(FATAL_ERROR "The trial version doesn't use licence keys: turn LUMEN_LICENSING off.")
endif()
if(LUMEN_TRIAL)
    set(LUMEN_PRODUCT "Lumen Trial")
    set(LUMEN_PLUGIN_CODE LmT1)
    set(LUMEN_TRIAL_VALUE 1)
    set(LUMEN_BUNDLE_ARGS BUNDLE_ID "com.lumenaudio.lumen.trial")
else()
    set(LUMEN_PRODUCT "Lumen")
    set(LUMEN_PLUGIN_CODE Lm01)
    set(LUMEN_TRIAL_VALUE 0)
    set(LUMEN_BUNDLE_ARGS "")
endif()
if(LUMEN_LICENSING)
    set(LUMEN_LICENSING_VALUE 1)
else()
    set(LUMEN_LICENSING_VALUE 0)
endif()
set(LUMEN_LICENSE_DEFS
    LUMEN_LICENSING=${LUMEN_LICENSING_VALUE}
    LUMEN_TRIAL=${LUMEN_TRIAL_VALUE}
    LUMEN_LICENSE_URL="${LUMEN_LICENSE_URL}"
    LUMEN_PURCHASE_URL="${LUMEN_PURCHASE_URL}"
    LUMEN_VERSION="${PROJECT_VERSION}")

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
    Source/Presets.cpp
    Source/License.cpp)

juce_add_plugin(Lumen
    COMPANY_NAME "Lumen Audio"
    PLUGIN_MANUFACTURER_CODE Lumn
    PLUGIN_CODE ${LUMEN_PLUGIN_CODE}
    ${LUMEN_BUNDLE_ARGS}
    FORMATS ${LUMEN_FORMATS}
    PRODUCT_NAME "${LUMEN_PRODUCT}"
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
    ${LUMEN_LICENSE_DEFS}
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Lumen
    PRIVATE
        juce::juce_audio_utils
        juce::juce_cryptography
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(LUMEN_BUILD_RENDER)
    juce_add_console_app(LumenRender PRODUCT_NAME "LumenRender")
    target_sources(LumenRender PRIVATE Tools/RenderCheck.cpp ${LUMEN_SOURCES})
    target_compile_definitions(LumenRender PRIVATE
        ${LUMEN_LICENSE_DEFS}
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(LumenRender
        PRIVATE
            juce::juce_audio_utils
            juce::juce_cryptography
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    # Promo video renderer (see .github/workflows/promo-video.yml)
    juce_add_console_app(LumenPromo PRODUCT_NAME "LumenPromo")
    target_sources(LumenPromo PRIVATE Tools/PromoVideo.cpp ${LUMEN_SOURCES})
    target_compile_definitions(LumenPromo PRIVATE
        ${LUMEN_LICENSE_DEFS}
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0)
    target_link_libraries(LumenPromo
        PRIVATE
            juce::juce_audio_utils
            juce::juce_cryptography
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
