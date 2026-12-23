cmake_minimum_required(VERSION 3.22)
project(NexusVOX VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(VOX_DSP_ONLY "Build standalone DSP test without JUCE" OFF)
enable_testing()
add_executable(vox_dsp_tests tests/DspTests.cpp)
target_include_directories(vox_dsp_tests PRIVATE Source)
add_test(NAME vox_dsp_tests COMMAND vox_dsp_tests)
if(VOX_DSP_ONLY)
    return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
set(VOX_FORMATS VST3)
if(APPLE)
    list(APPEND VOX_FORMATS AU)
endif()
juce_add_plugin(VOX
    COMPANY_NAME "Nexus Studio"
    BUNDLE_ID "com.nexusstudio.vox"
    PLUGIN_MANUFACTURER_CODE NxSt
    PLUGIN_CODE NvoX
    FORMATS ${VOX_FORMATS}
    PRODUCT_NAME "VOX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)
target_sources(VOX PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(VOX PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(VOX PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
