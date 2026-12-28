cmake_minimum_required(VERSION 3.24)
project(ContourLab VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12
    URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ContourLab
    COMPANY_NAME "Contour Lab Audio"
    BUNDLE_ID audio.contourlab.effect
    PLUGIN_MANUFACTURER_CODE CtLb
    PLUGIN_CODE Cntr
    PRODUCT_NAME "Contour Lab"
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_SYNTH FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicEffect
    VST3_CATEGORIES Fx Modulation
    FORMATS AU VST3)

target_sources(ContourLab PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(ContourLab PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ContourLab PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

include(CTest)
if(APPLE AND BUILD_TESTING)
    add_executable(ContourLabCheck Tests/ProcessorCheck.cpp)
    target_include_directories(ContourLabCheck PRIVATE Source)
    target_link_libraries(ContourLabCheck PRIVATE ContourLab juce::juce_audio_utils)
    add_test(NAME ContourLabCheck COMMAND ContourLabCheck)
endif()
