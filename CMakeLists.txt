cmake_minimum_required(VERSION 3.22)
project(Tailform VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
# Static MSVC runtime: the .vst3 works without the VC++ redistributable installed
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
    # keep symbols (a separate .pdb) so a crash in a host can be traced to a line
    add_compile_options("$<$<CONFIG:Release>:/Zi>")
    add_link_options("$<$<CONFIG:Release>:/DEBUG>" "$<$<CONFIG:Release>:/OPT:REF>" "$<$<CONFIG:Release>:/OPT:ICF>")
endif()

# Use a local JUCE checkout if JUCE_DIR is given, otherwise download it.
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(TF_FORMATS VST3 AU)
else()
    set(TF_FORMATS VST3)
endif()

juce_add_plugin(Tailform
    COMPANY_NAME "Tailform"
    PLUGIN_MANUFACTURER_CODE Tlfm
    PLUGIN_CODE Tlf1
    FORMATS ${TF_FORMATS}
    PRODUCT_NAME "Tailform"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Tailform PRIVATE
    source/PluginProcessor.cpp
    source/PluginEditor.cpp)

target_include_directories(Tailform PRIVATE dsp source)

target_compile_definitions(Tailform PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_MP3AUDIOFORMAT=1)

# Headless Linux CI/dev boxes may lack some X11 extension headers; these are optional for us.
if(UNIX AND NOT APPLE)
    target_compile_definitions(Tailform PUBLIC
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
endif()

target_link_libraries(Tailform
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Link-time optimisation is left off on Windows: it was implicated in a crash-on-click in FL Studio (see ShiverMill).
if(NOT WIN32)
    target_link_libraries(Tailform PUBLIC juce::juce_recommended_lto_flags)
endif()

# ---- headless test harness (not part of the plugin build)
option(TAILFORM_BUILD_TESTS "Build the headless test app" OFF)
if(TAILFORM_BUILD_TESTS)
    juce_add_console_app(TailformTest PRODUCT_NAME "TailformTest")
    target_sources(TailformTest PRIVATE tests/PluginTest.cpp source/PluginProcessor.cpp source/PluginEditor.cpp)
    target_include_directories(TailformTest PRIVATE dsp source)
    target_compile_definitions(TailformTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Tailform" JUCE_STANDALONE_APPLICATION=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    if(UNIX AND NOT APPLE)
        target_compile_definitions(TailformTest PRIVATE JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    endif()
    target_link_libraries(TailformTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)

    add_executable(TailformRender tools/render.cpp)
    target_include_directories(TailformRender PRIVATE dsp)
endif()
