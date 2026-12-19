# FR4NKY — the monster synth lab: parts of swtdr34mz's plugins in one, the plugin (VST3, AU on the Mac) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DFR4NKY_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the release's own number (VERSION), also the one the DAW shows in the plugin's info
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PLUGIN_VERSION LIMIT_COUNT 1)
string(STRIP "${PLUGIN_VERSION}" PLUGIN_VERSION)
project(FR4NKY VERSION ${PLUGIN_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)          # (FIKH-ST's C core: _Static_assert; MSVC needs /std:c11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(FR4NKY_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(FR4NKY_JUCE_DIR)
    add_subdirectory(${FR4NKY_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(FR4NKY_FORMATS VST3 Standalone)
if(FR4NKY_LOCAL_TEST)
    set(FR4NKY_FORMATS VST3)
endif()
if(APPLE)
    list(APPEND FR4NKY_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND FR4NKY_FORMATS LV2)
endif()

juce_add_plugin(Fr4nky
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "FR4NKY"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.fr4nky"
    LV2URI "https://github.com/swtdr34mz-afk/FR4NKY"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE Fr4k
    FORMATS ${FR4NKY_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE)

file(GLOB FR4NKY_ART RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS res/art/* res/skin/*.jpg)
juce_add_binary_data(Fr4nkyData SOURCES
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    fonts/FiraSans-ExtraBold.ttf
    fonts/AnonymousPro-Bold.ttf
    res/swtdr34mz-tag.png
    ${FR4NKY_ART})

include(dsp/sources.cmake)
set(FR4NKY_SOURCES
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/ui/Look.cpp
    src/ui/Render.cpp
    src/ui/DonorArt.cpp
    ${FR4NKY_DSP})
target_sources(Fr4nky PRIVATE ${FR4NKY_SOURCES})
target_include_directories(Fr4nky PRIVATE dsp src)

target_compile_definitions(Fr4nky PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Fr4nky PRIVATE
    Fr4nkyData
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# a picture of the editor, without a window (tools/snapshot.cpp): -DFR4NKY_SNAPSHOT=ON
option(FR4NKY_SNAPSHOT "build Fr4nkyShot, the editor's picture" OFF)
if(FR4NKY_SNAPSHOT)
    juce_add_console_app(Fr4nkyShot PRODUCT_NAME "Fr4nkyShot")
    target_sources(Fr4nkyShot PRIVATE tools/snapshot.cpp ${FR4NKY_SOURCES})
    target_include_directories(Fr4nkyShot PRIVATE dsp src)
    target_compile_definitions(Fr4nkyShot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_ALSA=0 JUCE_JACK=0
        JucePlugin_Build_Standalone=0)
    target_link_libraries(Fr4nkyShot PRIVATE Fr4nkyData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
