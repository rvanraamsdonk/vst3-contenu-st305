cmake_minimum_required(VERSION 3.22)

project(StixMaster VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(STIXMASTER_JUCE_PATH "" CACHE PATH "Use a local JUCE checkout instead of downloading")

enable_testing()

# ---- Sound engine tests and renderer (no dependencies) ----
add_executable(engine_tests tests/engine_tests.cpp)
add_test(NAME engine_tests COMMAND engine_tests)
add_executable(render tools/render.cpp)

if(STIXMASTER_JUCE_PATH)
    add_subdirectory(${STIXMASTER_JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.8
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(StixMaster
    PRODUCT_NAME "StixMaster"
    COMPANY_NAME "Contenu"
    BUNDLE_ID "nl.contenu.stixmaster"
    PLUGIN_MANUFACTURER_CODE Cntn
    PLUGIN_CODE Sm35
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Drum
    COPY_PLUGIN_AFTER_BUILD FALSE)

execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE STIXMASTER_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT STIXMASTER_COMMIT)
    set(STIXMASTER_COMMIT "local")
endif()

target_sources(StixMaster PRIVATE plugin/PluginProcessor.cpp)
target_include_directories(StixMaster PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(StixMaster PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    STIXMASTER_COMMIT="${STIXMASTER_COMMIT}")

target_link_libraries(StixMaster
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)
