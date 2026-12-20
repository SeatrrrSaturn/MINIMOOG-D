cmake_minimum_required(VERSION 3.22)
project(moog VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "D:/work/_deps/juce" CACHE PATH "JUCE source tree")
set(JUCE_BUILD_HELPER_TOOLS ON CACHE BOOL "" FORCE)
add_subdirectory(${JUCE_DIR} juce_build)

if(TARGET juceaide AND NOT TARGET juce::juceaide)
    add_executable(juce::juceaide IMPORTED GLOBAL)
    set_target_properties(juce::juceaide PROPERTIES
        IMPORTED_LOCATION "${CMAKE_BINARY_DIR}/juce_build/extras/Build/juceaide/juceaide_artefacts/Release/juceaide.exe")
endif()

if(MSVC)
    add_compile_options(/fp:fast /arch:AVX2 /utf-8 $<$<CONFIG:Release>:/O2>)
endif()

juce_add_plugin(MoogPlugin
    COMPANY_NAME "Seater Saturn"
    PLUGIN_MANUFACTURER_CODE Satr
    PLUGIN_CODE Mmd1
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_NAME "MINIMOOG D")

target_sources(MoogPlugin PRIVATE
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Dsp/MoogEngine.cpp
    Source/Dsp/MoogPresets.cpp)

target_include_directories(MoogPlugin PRIVATE Source Source/Dsp Source/Plugin)

target_compile_definitions(MoogPlugin PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_APPLICATION_NAME_STRING="MINIMOOG D"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")

target_link_libraries(MoogPlugin PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags)

if(TARGET juceaide)
    add_dependencies(MoogPlugin juceaide)
    if(TARGET MoogPlugin_VST3)
        add_dependencies(MoogPlugin_VST3 juceaide)
    endif()
endif()

# Offline DSP test binary (plain MSVC build, no JUCE)
add_executable(moog_tests
    Tools/moog_tests.cpp
    Source/Dsp/MoogEngine.cpp
    Source/Dsp/MoogPresets.cpp)
target_include_directories(moog_tests PRIVATE Source/Dsp)

# UI snapshot helper
juce_add_console_app(MoogShot PRODUCT_NAME "moog_shot")
target_sources(MoogShot PRIVATE
    Tools/shot.cpp
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.cpp
    Source/Dsp/MoogEngine.cpp
    Source/Dsp/MoogPresets.cpp)
target_include_directories(MoogShot PRIVATE Source Source/Dsp Source/Plugin)
target_compile_definitions(MoogShot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="moog_shot"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(MoogShot PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)

# Minimal GUI host for the installed VST3
juce_add_console_app(MoogMiniHost PRODUCT_NAME "moog_minihost")
target_sources(MoogMiniHost PRIVATE Tools/minihost.cpp)
target_include_directories(MoogMiniHost PRIVATE Source)
target_compile_definitions(MoogMiniHost PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="moog_minihost"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(MoogMiniHost PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)

# Host smoke test: loads the installed VST3 via JUCE VST3PluginFormat and renders audio
juce_add_console_app(MoogHostTest PRODUCT_NAME "moog_hosttest")
target_sources(MoogHostTest PRIVATE Tools/hosttest.cpp)
target_include_directories(MoogHostTest PRIVATE Source)
target_compile_definitions(MoogHostTest PRIVATE
    JUCE_PLUGINHOST_VST3=1
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_APPLICATION_NAME_STRING="moog_hosttest"
    JUCE_APPLICATION_VERSION_STRING="1.0.0")
target_link_libraries(MoogHostTest PRIVATE
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags)