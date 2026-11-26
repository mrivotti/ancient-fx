cmake_minimum_required(VERSION 3.22)

# The oldest macOS the binaries run on. Without it they need the build machine's own macOS version.
# It has to be set before project(). Pass -DCMAKE_OSX_DEPLOYMENT_TARGET=... to choose another.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

project(AncientFx VERSION 0.4.0)

# Windows: link the Visual C++ runtime into the plugin, so users don't have to install it.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is fetched automatically at configure time (needs network on first build).
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# AU is macOS-only, so Windows builds get VST3 and Standalone.
if (APPLE)
    set(PLUGIN_FORMATS AU VST3 Standalone)
else()
    set(PLUGIN_FORMATS VST3 Standalone)
endif()

juce_add_plugin(AncientFx
    COMPANY_NAME             "Ancient Audio"
    COMPANY_WEBSITE          "https://audio.ancientbug.com"
    BUNDLE_ID                "com.ancientaudio.ancientfx"
    PLUGIN_MANUFACTURER_CODE AnAu
    PLUGIN_CODE              Dlrv
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANT_VIEWPORT     FALSE
    PLUGIN_NAME              "AncientFx"
    FORMATS                  ${PLUGIN_FORMATS}
    PRODUCT_NAME             "AncientFx")

target_sources(AncientFx PRIVATE
    Source/PluginProcessor.cpp
    Source/GrainCloud.cpp
    Source/GrainCloud.h
    Source/PitchShifter.h
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/AncientUI.h
    Source/Header.h
    Source/Theme.h)

target_compile_definitions(AncientFx PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(AncientFx PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# Link-time optimisation makes the final link much slower. It is off by default
# for quick builds; turn it on for a release build with -DAF_LTO=ON.
option (AF_LTO "Enable link-time optimisation (slower link)" OFF)
if (AF_LTO)
    target_link_libraries (AncientFx PUBLIC juce::juce_recommended_lto_flags)
endif()

# Offline render tests: cmake -B build -DAF_TESTS=ON && cmake --build build --target AncientFxTests
# then run build/AncientFxTests_artefacts/*/AncientFxTests
option (AF_TESTS "Build the offline render tests" OFF)
if (AF_TESTS)
    juce_add_console_app(AncientFxTests PRODUCT_NAME "AncientFxTests")
    target_sources(AncientFxTests PRIVATE Tests/RenderTests.cpp)
    target_compile_definitions(AncientFxTests PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(AncientFxTests PRIVATE
        AncientFx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endif()
