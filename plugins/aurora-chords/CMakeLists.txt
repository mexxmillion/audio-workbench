cmake_minimum_required(VERSION 3.24)
project(AuroraChords VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.12
    URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)

function(aurora_plugin target)
    juce_add_plugin(${target}
        COMPANY_NAME "Aurora Audio"
        PRODUCT_NAME "Aurora Chords"
        PLUGIN_MANUFACTURER_CODE AuRa
        PLUGIN_CODE ArCd
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        ${ARGN})
    target_sources(${target} PRIVATE Source/Chords.cpp Source/Processor.cpp Source/Editor.cpp)
    target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(${target} PRIVATE juce::juce_audio_processors juce::juce_gui_extra
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endfunction()

if(APPLE)
    aurora_plugin(AuroraAU BUNDLE_ID audio.aurorachords.midifx IS_MIDI_EFFECT TRUE FORMATS AU)
endif()
aurora_plugin(AuroraVST3 BUNDLE_ID audio.aurorachords.instrument IS_SYNTH TRUE
    VST3_CATEGORIES Instrument Tools FORMATS VST3)

include(CTest)
if(APPLE AND BUILD_TESTING)
    add_executable(AuroraCheck Tests/AuroraCheck.cpp)
    target_include_directories(AuroraCheck PRIVATE Source)
    target_link_libraries(AuroraCheck PRIVATE AuroraVST3 juce::juce_audio_processors)
    target_compile_definitions(AuroraCheck PRIVATE JUCE_PLUGINHOST_VST3=1)
    add_dependencies(AuroraCheck AuroraVST3_VST3)
    add_test(NAME AuroraCheck COMMAND AuroraCheck "$<TARGET_BUNDLE_DIR:AuroraVST3_VST3>")
endif()
