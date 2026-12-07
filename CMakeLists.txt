# ═══════════════════════════════════════════════════════════════════
#  Fraktal612 – plattformübergreifender Build (Windows / Linux / macOS)
#
#  Auf dem Mac arbeitest du weiter wie gewohnt mit dem Projucer + Xcode.
#  Diese Datei wird vom automatischen GitHub-Build für Windows und Linux
#  benutzt (siehe .github/workflows/build.yml).
#
#  Manuell bauen:
#     cmake -B build -DCMAKE_BUILD_TYPE=Release
#     cmake --build build --config Release
#  Mit eigener JUCE-Kopie:   -DJUCE_DIR=/pfad/zu/JUCE
# ═══════════════════════════════════════════════════════════════════
cmake_minimum_required(VERSION 3.22)
project(Fraktal612 VERSION 1.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# ── JUCE holen ─────────────────────────────────────────────────────
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.6
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(FRAKTAL_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND FRAKTAL_FORMATS AU)
endif()

# ── Plugin ─────────────────────────────────────────────────────────
# WICHTIG: Manufacturer- und Plugin-Code müssen gleich bleiben wie im
# Projucer-Projekt (Manu / Erg7) – sonst erkennen DAWs alte Projekte nicht.
juce_add_plugin(Fraktal612
    PRODUCT_NAME               "Fraktal612"
    VERSION                    1.4.0
    COMPANY_NAME               "RichsPlugins"
    COMPANY_WEBSITE            "https://richblaha.com"
    COMPANY_EMAIL              "contact@richblaha.com"
    COMPANY_COPYRIGHT          "(c) 2026 Richard Blaha"
    DESCRIPTION                "Fraktal612 chaos & fractal synthesizer"
    BUNDLE_ID                  com.richsplugins.Fraktal612
    PLUGIN_MANUFACTURER_CODE   Manu
    PLUGIN_CODE                Erg7
    IS_SYNTH                   TRUE
    NEEDS_MIDI_INPUT           TRUE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD    FALSE
    ICON_BIG                   "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fraktal612_Icon.png"
    VST3_CATEGORIES            Instrument Synth
    AU_MAIN_TYPE               kAudioUnitType_MusicDevice
    FORMATS                    ${FRAKTAL_FORMATS})

juce_generate_juce_header(Fraktal612)

target_sources(Fraktal612 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Fraktal612 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Fraktal612
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_audio_devices
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
