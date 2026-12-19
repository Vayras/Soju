cmake_minimum_required(VERSION 3.22)
project(soju VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory(${JUCE_DIR} juce)
else()
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(juce)
endif()

set(SOJU_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SOJU_FORMATS AU)
endif()

juce_add_plugin(soju
    COMPANY_NAME "Tushar"
    COMPANY_WEBSITE "https://github.com/Vayras/soju"
    BUNDLE_ID "com.tushar.soju"
    PLUGIN_MANUFACTURER_CODE Tshr
    PLUGIN_CODE Soju
    PRODUCT_NAME "soju"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Sampler
    FORMATS ${SOJU_FORMATS})

target_sources(soju PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Pack.cpp
    Source/MicroFreakDsp.h)

target_compile_definitions(soju PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_FLAC=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(soju
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(SOJU_TESTS "Build the offline render test" OFF)
if(SOJU_TESTS)
    juce_add_console_app(soju_render PRODUCT_NAME "soju_render")
    target_sources(soju_render PRIVATE tests/render.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Pack.cpp Source/MicroFreakDsp.h)
    target_compile_definitions(soju_render PRIVATE JUCE_USE_FLAC=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SOJU_NO_PLUGIN_ENTRY=1)
    target_link_libraries(soju_render PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
    juce_add_console_app(soju_rig PRODUCT_NAME "soju_rig")
    target_sources(soju_rig PRIVATE tests/rig.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Pack.cpp Source/MicroFreakDsp.h)
    target_compile_definitions(soju_rig PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_FLAC=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SOJU_NO_PLUGIN_ENTRY=1)
    target_link_libraries(soju_rig PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
    juce_add_console_app(soju_tests PRODUCT_NAME "soju_tests")
    target_sources(soju_tests PRIVATE tests/dsp_tests.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Pack.cpp Source/MicroFreakDsp.h)
    target_compile_definitions(soju_tests PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_FLAC=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SOJU_NO_PLUGIN_ENTRY=1)
    target_link_libraries(soju_tests PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
    juce_add_console_app(soju_ui_snap PRODUCT_NAME "soju_ui_snap")
    target_sources(soju_ui_snap PRIVATE tests/ui_snap.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Pack.cpp Source/MicroFreakDsp.h)
    target_compile_definitions(soju_ui_snap PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_FLAC=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SOJU_NO_PLUGIN_ENTRY=1)
    target_link_libraries(soju_ui_snap PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
