cmake_minimum_required(VERSION 3.22)
project(PrismRack VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is downloaded automatically. To use a local copy instead:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PrismRack
    COMPANY_NAME "Prism Audio"
    PRODUCT_NAME "Prism Rack"
    BUNDLE_ID "com.prismaudio.prismrack"
    PLUGIN_MANUFACTURER_CODE Prsm
    PLUGIN_CODE PrRk
    FORMATS VST3 AU Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Delay Reverb Modulation Distortion
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(PrismRack PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(PrismRack PRIVATE Source)

target_compile_definitions(PrismRack PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(PrismRack
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- Optional offline test runner (not needed to use the plugin)
option(PRISM_BUILD_TESTS "Build the offline DSP test runner" OFF)
if(PRISM_BUILD_TESTS)
    juce_add_console_app(PrismRackTests PRODUCT_NAME "PrismRackTests")
    target_sources(PrismRackTests PRIVATE Tests/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(PrismRackTests PRIVATE Source)
    target_compile_definitions(PrismRackTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Prism Rack")
    target_link_libraries(PrismRackTests PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
