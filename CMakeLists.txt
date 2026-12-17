# PROBLEM 6 (formerly PROPHET 67) — the plugin (VST3, AU on the Mac) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DP67_JUCE_DIR=/path/to/JUCE).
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
project(PROPHET67 VERSION ${PLUGIN_VERSION} LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(P67_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(P67_JUCE_DIR)
    add_subdirectory(${P67_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(P67_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND P67_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND P67_FORMATS LV2)
endif()

juce_add_plugin(Prophet67
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "PROBLEM 6"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.prophet67"
    LV2URI "https://github.com/swtdr34mz-afk/PROBLEM-6-VST"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE Ph67
    FORMATS ${P67_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "PROBLEM 6 uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(P67Fonts SOURCES
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    fonts/FiraSans-ExtraBold.ttf
    fonts/AnonymousPro-Bold.ttf
    res/swtdr34mz-tag.png
    swtd-hw/synths/sequential-prophet-6.json)

target_sources(Prophet67 PRIVATE
    src/P67Engine.cpp
    src/P6Import.cpp
    swtd-remote/SwtdRemote.cpp
    swtd-hw/SwtdHw.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/ui/Look.cpp
    src/ui/Controls.cpp
    src/ui/Render.cpp
    dsp/params.c
    dsp/presets.c
    src/vst_presets.c)

target_include_directories(Prophet67 PRIVATE shim dsp src swtd-remote swtd-hw)

target_compile_definitions(Prophet67 PUBLIC
    P67_PLUGIN=1
    PLAT_HOST=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Prophet67
    PRIVATE
        P67Fonts
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# CLAP (Bitwig, Reaper, FL Studio, Studio One …) from the free-audio JUCE extension: the same plugin, one more format
FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG 1a1f724153f7fe9960804b045d8d708f3eb29ac3)   # (main, 9.12.2026: the tags are older than JUCE 8)
FetchContent_MakeAvailable(clap_juce_extensions)
clap_juce_extensions_plugin(TARGET Prophet67
    CLAP_ID "com.swtdr34mz.problem6"
    CLAP_FEATURES instrument synthesizer stereo)

# a picture of the editor, without a window (tools/snapshot.cpp): -DP67_SNAPSHOT=ON
option(P67_SNAPSHOT "build Problem6Shot, the editor's picture" OFF)
if(P67_SNAPSHOT)
    juce_add_console_app(Problem6Shot PRODUCT_NAME "Problem6Shot")
    target_sources(Problem6Shot PRIVATE tools/snapshot.cpp src/P67Engine.cpp src/P6Import.cpp swtd-remote/SwtdRemote.cpp swtd-hw/SwtdHw.cpp
        src/PluginProcessor.cpp src/PluginEditor.cpp src/ui/Look.cpp src/ui/Controls.cpp src/ui/Render.cpp dsp/params.c dsp/presets.c
        src/vst_presets.c)
    target_include_directories(Problem6Shot PRIVATE shim dsp src swtd-remote swtd-hw)
    target_compile_definitions(Problem6Shot PRIVATE P67_PLUGIN=1 PLAT_HOST=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1 JucePlugin_Build_Standalone=0)
    target_link_libraries(Problem6Shot PRIVATE P67Fonts juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
