cmake_minimum_required(VERSION 3.22)
# Windows: Laufzeit fest einbauen, damit das Plugin ohne Visual-C++-Redistributable läuft
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(BoppCut VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

option(BOPP_COPY_AFTER_BUILD "Plugin nach dem Build in den VST3-Ordner kopieren" ON)

juce_add_plugin(BoppCut
    COMPANY_NAME "BoppAudio"
    PLUGIN_MANUFACTURER_CODE Bopp
    PLUGIN_CODE Bcut
    FORMATS VST3 Standalone
    PRODUCT_NAME "BOPP-CUT"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD ${BOPP_COPY_AFTER_BUILD}
    VST3_CATEGORIES Fx)

juce_generate_juce_header(BoppCut)

# Optional: eigene TTF-Schrift. Datei als Resources/BoppFont.ttf ablegen (siehe Resources/README.txt)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Resources/BoppFont.ttf")
    juce_add_binary_data(BoppAssets SOURCES Resources/BoppFont.ttf)
    set_target_properties(BoppAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
    target_compile_definitions(BoppCut PRIVATE BOPP_HAS_FONT=1)
    target_link_libraries(BoppCut PRIVATE BoppAssets)
else()
    target_compile_definitions(BoppCut PRIVATE BOPP_HAS_FONT=0)
endif()

target_sources(BoppCut PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(BoppCut PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(BoppCut
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
