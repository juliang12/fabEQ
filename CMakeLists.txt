cmake_minimum_required(VERSION 3.22)
project(FabEQ VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Path to your JUCE installation ---
# Change this to where you cloned/installed JUCE
set(JUCE_PATH "C:/JUCE" CACHE PATH "Path to JUCE")

add_subdirectory(${JUCE_PATH} JUCE)

juce_add_plugin(FabEQ
    COMPANY_NAME "YourStudio"
    PLUGIN_MANUFACTURER_CODE Fabq
    PLUGIN_CODE Feqx
    FORMATS VST3 Standalone
    PRODUCT_NAME "FabEQ"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES "Fx" "EQ"
)

target_sources(FabEQ PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/EQBand.cpp
)

juce_generate_juce_header(FabEQ)

target_include_directories(FabEQ PRIVATE src)

target_compile_definitions(FabEQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(FabEQ PRIVATE
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_dsp
    juce::juce_opengl
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
