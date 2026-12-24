cmake_minimum_required(VERSION 3.22)

project(NeptunePhoton333 VERSION 0.1.4 LANGUAGES C CXX)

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
    VERSION                     0.1.4
    FORMATS                     ${PHOTON_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    VST3_CATEGORIES             Instrument Synth
    DESCRIPTION                 "Monophonic dual-VCO acid bassline synthesizer with 64-step sequencer")

set(PHOTON_SOURCES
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
    Source/gui/Overlays.cpp
    Source/gui/PanelBase.cpp
    Source/gui/BasicPanel.cpp
    Source/gui/Monitor.cpp
    Source/gui/InlineValueEditor.cpp)
target_sources(NeptunePhoton333 PRIVATE ${PHOTON_SOURCES})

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

# Processor test: preset headroom, project recall and back-to-back notes. Builds the real processor (same sources as the plugin) as a
# console app, renders every factory preset and requires peaks <= -6 dBFS at 0 dB boost.
juce_add_console_app(PhotonPresetTest PRODUCT_NAME "PhotonPresetTest")
target_sources(PhotonPresetTest PRIVATE Tests/PresetLevelTest.cpp Tests/StateTest.cpp Tests/StereoTest.cpp ${PHOTON_SOURCES})
target_include_directories(PhotonPresetTest PRIVATE Source)
target_compile_definitions(PhotonPresetTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(PhotonPresetTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)

# CPU benchmark (not part of the normal build): see .github/workflows/bench.yml
juce_add_console_app(PhotonCpuBench PRODUCT_NAME "PhotonCpuBench")
target_sources(PhotonCpuBench PRIVATE Tests/CpuBench.cpp ${PHOTON_SOURCES})
target_include_directories(PhotonCpuBench PRIVATE Source)
target_compile_definitions(PhotonCpuBench PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(PhotonCpuBench PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)