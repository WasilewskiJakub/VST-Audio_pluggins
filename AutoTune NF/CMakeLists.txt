cmake_minimum_required(VERSION 3.22)

project(AuroraTuneNF VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_CANDIDATES
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/JUCE"
    "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/JUCE"
    "${CMAKE_CURRENT_SOURCE_DIR}/../delay/vendor/JUCE"
)

if(DEFINED ENV{JUCE_DIR})
    list(PREPEND JUCE_CANDIDATES "$ENV{JUCE_DIR}")
endif()

foreach(candidate ${JUCE_CANDIDATES})
    if(EXISTS "${candidate}/CMakeLists.txt")
        set(JUCE_DIR "${candidate}")
        break()
    endif()
endforeach()

if(NOT JUCE_DIR)
    message(FATAL_ERROR "JUCE was not found. Expected it in vendor/JUCE, ../vendor/JUCE, or ../delay/vendor/JUCE.")
endif()

add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_plugin(AuroraTuneNF
    COMPANY_NAME "NeuralForge"
    BUNDLE_ID "com.neuralforge.auroratunenf"
    PLUGIN_MANUFACTURER_CODE NFrg
    PLUGIN_CODE ATnf
    FORMATS VST3
    PRODUCT_NAME "AuroraTune NF"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(AuroraTuneNF
    PRIVATE
        Source/PluginEditor.cpp
        Source/PluginProcessor.cpp
        Source/PitchEngine.cpp
)

target_compile_definitions(AuroraTuneNF
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AuroraTuneNF
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(AuroraTuneNF)
