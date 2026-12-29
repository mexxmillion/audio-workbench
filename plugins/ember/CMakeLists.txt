cmake_minimum_required(VERSION 3.22)
project(Ember VERSION 1.16.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(JUCE_DIR "" CACHE PATH "JUCE source")
add_subdirectory("${JUCE_DIR}" JUCE)
juce_add_plugin(Ember COMPANY_NAME "Copper Sound" BUNDLE_ID audio.coppersound.ember
PLUGIN_MANUFACTURER_CODE Cpsd PLUGIN_CODE Embr FORMATS AU VST3 Standalone
VST3_AUTO_MANIFEST FALSE IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE PRODUCT_NAME "Ember")
target_sources(Ember PRIVATE Plugin.cpp)
target_compile_definitions(Ember PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
juce_add_binary_data(EmberPanel SOURCES Panel.png Metal.png)
target_link_libraries(Ember PRIVATE EmberPanel juce::juce_audio_utils)
