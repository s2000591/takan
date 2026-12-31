cmake_minimum_required(VERSION 3.22)
project(Takanta VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
    add_compile_options(/utf-8)
endif()
enable_testing()
add_executable(LoomTest Test.cpp)
add_test(NAME LoomDSP COMMAND LoomTest)
option(DSP_ONLY "Skip JUCE" OFF)
if(DSP_ONLY)
    return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Takanta COMPANY_NAME "Attic Workshop" BUNDLE_ID fi.s2000591.takanta
    PLUGIN_MANUFACTURER_CODE Sgoh PLUGIN_CODE Tkan
    FORMATS VST3 Standalone PRODUCT_NAME "Takanta"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE)
target_sources(Takanta PRIVATE Plugin.cpp)
target_compile_definitions(Takanta PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Takanta PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

# Render the real editor without launching an audio device.
add_executable(Snapshot Snapshot.cpp)
target_compile_definitions(Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Snapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
