cmake_minimum_required(VERSION 3.22)
project(KNOCK VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(KNOCK_DSP_ONLY "Build only dependency-free DSP tests" OFF)
enable_testing()
add_executable(KNOCK_DSPTests tests/dsp.cpp)
target_include_directories(KNOCK_DSPTests PRIVATE Source)
add_test(NAME KNOCK_DSPTests COMMAND KNOCK_DSPTests)
if(KNOCK_DSP_ONLY)
    return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
set(KNOCK_FORMATS VST3)
if(APPLE)
    list(APPEND KNOCK_FORMATS AU)
endif()
juce_add_plugin(KNOCK COMPANY_NAME "Nexus Studio" BUNDLE_ID "studio.nexus.knock"
    PLUGIN_MANUFACTURER_CODE NxSt PLUGIN_CODE Knk1
    FORMATS ${KNOCK_FORMATS} PRODUCT_NAME "KNOCK"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Dynamics AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(KNOCK PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(KNOCK PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(KNOCK PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
