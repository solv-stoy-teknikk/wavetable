cmake_minimum_required(VERSION 3.22)

project("Sølv Wavetable" VERSION 0.0.1)

# ── JUCE ──────────────────────────────────────────────────────────────────────
# Adjust this path if JUCE lives elsewhere on your machine.
set(JUCE_PATH "$ENV{HOME}/JUCE" CACHE PATH "Path to the JUCE root directory")
add_subdirectory(${JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)

# ── Binary assets ─────────────────────────────────────────────────────────────
juce_add_binary_data(SolvAssets
    SOURCES
        Assets/icon.png
        Assets/fonts/ChakraPetch-Regular.ttf
        Assets/fonts/ChakraPetch-Bold.ttf
        Assets/graphics/knob_base.svg
        Assets/graphics/logo.svg
        Assets/graphics/panel_border.svg
        Assets/graphics/background_texture.png
        Assets/graphics/button_power_off.png
        Assets/graphics/button_power_on.png
)

# ── Plugin target ─────────────────────────────────────────────────────────────
juce_add_plugin(solvwt_plugin
    # Identity
    VERSION                     0.0.1
    COMPANY_NAME                "Sølv Teknikk"
    COMPANY_COPYRIGHT           "2026 © sølv teknikk"
    COMPANY_WEBSITE             "https://github.com/solv-stoy-teknikk"
    COMPANY_EMAIL               "support@nativeit.net"
    BUNDLE_ID                   com.SolvTeknikk.solvwt

    # Plugin metadata
    PLUGIN_NAME                 "Sølv Wavetable"
    PLUGIN_MANUFACTURER_CODE    Solv
    PLUGIN_CODE                 SlWt
    PLUGIN_DESCRIPTION          "Sølv Wavetable synthesizer"

    # I/O – synth: no audio inputs, stereo output
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE

    # Formats
    FORMATS                     VST3 LV2

    # Post-build copy destinations (Release)
    VST3_COPY_DIR               "$ENV{HOME}/.vst3"
    LV2_COPY_DIR                "$ENV{HOME}/.lv2"
    COPY_PLUGIN_AFTER_BUILD     TRUE

    # Icons
    ICON_SMALL                  Assets/icon.png
    ICON_BIG                    Assets/icon.png

    AAX_IDENTIFIER              com.SolvTeknikk.solvwt
)

juce_generate_juce_header(solvwt_plugin)

target_sources(solvwt_plugin
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SolvLookAndFeel.cpp
)

target_include_directories(solvwt_plugin
    PRIVATE
        Source
)
set_property(TARGET solvwt_plugin PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)

target_compile_definitions(solvwt_plugin
    PUBLIC
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_USE_FLAC=0
        JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(solvwt_plugin
    PRIVATE
        SolvAssets
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ── Standalone application target ────────────────────────────────────────────
# Builds the standalone JUCEApplication from Main.cpp / MainComponent.cpp.
juce_add_gui_app(solvwt
    VERSION                     0.0.1
    COMPANY_NAME                "Sølv Teknikk"
    BUNDLE_ID                   com.SolvTeknikk.solvwt.app
    PRODUCT_NAME                "Sølv Wavetable"
    ICON_SMALL                  Assets/icon.png
    ICON_BIG                    Assets/icon.png
)

target_sources(solvwt
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.cpp
        Source/SolvLookAndFeel.cpp
)

juce_generate_juce_header(solvwt)

target_include_directories(solvwt
    PRIVATE
        Source
)

target_compile_definitions(solvwt
    PRIVATE
        JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_USE_FLAC=0
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(solvwt
    PRIVATE
        SolvAssets
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
