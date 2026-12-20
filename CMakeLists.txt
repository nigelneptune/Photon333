cmake_minimum_required(VERSION 3.22)

project(NeptunePhoton333 VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

# ---------------------------------------------------------------------------
# JUCE: fetched at configure time. Pass -DFETCHCONTENT_SOURCE_DIR_JUCE=<path>
# to use a local checkout instead (offline / faster CI caches).
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

set(PHOTON_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PHOTON_FORMATS AU)
endif()

juce_add_plugin(NeptunePhoton333
    COMPANY_NAME                "Neptune Precision AudioWare"
    COMPANY_WEBSITE             "https://www.splitstems.com"
    BUNDLE_ID                   "com.planetneptune.photon333"
    PLUGIN_MANUFACTURER_CODE    Nptn
    PLUGIN_CODE                 Ph33
    PRODUCT_NAME                "Neptune Photon 333"
    VERSION                     0.1.1
    FORMATS                     ${PHOTON_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    VST3_CATEGORIES             Instrument Synth Mono
    DESCRIPTION                 "Monophonic dual-VCO acid bassline synthesizer with 64-step sequencer")

target_sources(NeptunePhoton333 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters.cpp
    Source/Presets.cpp
    Source/dsp/Voice.cpp
    Source/seq/Sequencer.cpp
    Source/seq/PatternTools.cpp
    Source/seq/Library.cpp
    Source/seq/Syx777.cpp
    Source/seq/Bank777Data.cpp
    Source/gui/Skins.cpp
    Source/gui/Widgets.cpp
    Source/gui/Overlays.cpp)

target_include_directories(NeptunePhoton333 PRIVATE Source)

target_compile_definitions(NeptunePhoton333 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(NeptunePhoton333
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Headless DSP sanity test (NaN/denormal/self-oscillation sweep at 44.1/48/96 kHz)
juce_add_console_app(PhotonDspTest PRODUCT_NAME "PhotonDspTest")
target_sources(PhotonDspTest PRIVATE Tests/DspTest.cpp Source/dsp/Voice.cpp
    Source/seq/Syx777.cpp Source/seq/Bank777Data.cpp)
target_include_directories(PhotonDspTest PRIVATE Source)
target_compile_definitions(PhotonDspTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(PhotonDspTest PRIVATE juce::juce_audio_basics juce::juce_recommended_config_flags)
