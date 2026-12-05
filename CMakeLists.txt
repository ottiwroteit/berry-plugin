cmake_minimum_required(VERSION 3.22)

project(Berry VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")

# Optional Avid AAX SDK path for Pro Tools Developer builds:
#   cmake -B build -DAAX_SDK_PATH="/path/to/AAX_SDK"
set(AAX_SDK_PATH "" CACHE PATH "Path to the Avid AAX SDK root directory (optional, enables Pro Tools AAX build)")

# Fetch JUCE 8 automatically during CMake configure
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(BERRY_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND BERRY_FORMATS AU)
endif()

if(AAX_SDK_PATH AND EXISTS "${AAX_SDK_PATH}")
    message(STATUS "Berry: Avid AAX SDK found at ${AAX_SDK_PATH} — enabling Pro Tools AAX target")
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND BERRY_FORMATS AAX)
else()
    message(STATUS "Berry: Building VST3/AU/Standalone (pass -DAAX_SDK_PATH=/path/to/AAX_SDK to also build Pro Tools AAX)")
endif()

juce_add_plugin(Berry
    COMPANY_NAME                "OttiAudio"
    PLUGIN_MANUFACTURER_CODE    Otti
    PLUGIN_CODE                 Brry
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     TRUE
    FORMATS                     ${BERRY_FORMATS}
    PRODUCT_NAME                "Berry"
    VST3_CATEGORIES             "Fx|Vocals|Modulation|Reverb|Tools"
    AAX_IDENTIFIER              "com.ottiaudio.berry"
    AAX_CATEGORY                "AAX_ePlugInCategory_Effect"
)

target_sources(Berry
    PRIVATE
        Source/BerryTypes.h
        Source/VocalMemoryDSP.h
        Source/LiveAudioTap.h
        Source/BerryCompanionClient.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

juce_generate_juce_header(Berry)

target_compile_definitions(Berry
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(Berry
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
