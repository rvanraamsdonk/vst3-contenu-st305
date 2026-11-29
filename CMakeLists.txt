cmake_minimum_required(VERSION 3.22)

project(StixMaster VERSION 0.3.0 LANGUAGES C CXX)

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
add_executable(levels tools/levels.cpp)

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

# The commit the build is made from, as build/generated/Commit.h (STIXMASTER_COMMIT), refreshed at every build.
set(STIXMASTER_GENERATED ${CMAKE_CURRENT_BINARY_DIR}/generated)
add_custom_target(StixMasterCommit
    COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_CURRENT_SOURCE_DIR} -DOUT=${STIXMASTER_GENERATED}/Commit.h -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/commit.cmake
    BYPRODUCTS ${STIXMASTER_GENERATED}/Commit.h
    COMMENT "Commit stamp")

# Contenu house typefaces (SIL Open Font License, see third_party/fonts).
juce_add_binary_data(StixMasterFonts HEADER_NAME FontData.h NAMESPACE FontData SOURCES
    third_party/fonts/Inter-Regular.ttf
    third_party/fonts/Inter-SemiBold.ttf
    third_party/fonts/InterDisplay-SemiBold.ttf
    third_party/fonts/JetBrainsMono-Medium.ttf
    third_party/fonts/Inter-OFL.txt
    third_party/fonts/JetBrainsMono-OFL.txt)
set_target_properties(StixMasterFonts PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# The Contenu owner's manual, built into the plugin (the menu's "Owner's manual" writes it out when no copy is beside it).
juce_add_binary_data(StixMasterManual HEADER_NAME ManualData.h NAMESPACE ManualData SOURCES docs/StixMaster-Manual.pdf)
set_target_properties(StixMasterManual PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(StixMaster PRIVATE
    plugin/PluginProcessor.cpp
    plugin/PluginEditor.cpp
    contenu/ui/Brand.cpp
    contenu/ui/Deck.cpp
    contenu/ui/Standalone.cpp)
target_include_directories(StixMaster PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${STIXMASTER_GENERATED})
add_dependencies(StixMaster StixMasterCommit)

target_compile_definitions(StixMaster PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(StixMaster
    PRIVATE
        StixMasterFonts
        StixMasterManual
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

option(STIXMASTER_BUILD_SNAPSHOT "Build the headless UI snapshot tool" OFF)
if(STIXMASTER_BUILD_SNAPSHOT)
    juce_add_console_app(ui_snapshot PRODUCT_NAME "ui_snapshot")
    target_sources(ui_snapshot PRIVATE
        tools/ui_snapshot.cpp
        plugin/PluginProcessor.cpp
        plugin/PluginEditor.cpp
        contenu/ui/Brand.cpp
        contenu/ui/Deck.cpp
        contenu/ui/Standalone.cpp)
    target_include_directories(ui_snapshot PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${STIXMASTER_GENERATED})
    add_dependencies(ui_snapshot StixMasterCommit)
    target_compile_definitions(ui_snapshot PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Name="StixMaster" JucePlugin_Desc="StixMaster" JucePlugin_Manufacturer="Contenu"
        JucePlugin_ManufacturerCode=0x436e746e JucePlugin_PluginCode=0x536d3335
        JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0
        JucePlugin_VersionCode=0x300 JucePlugin_VersionString="${PROJECT_VERSION}"
        JucePlugin_Build_Standalone=1)
    target_link_libraries(ui_snapshot PRIVATE StixMasterFonts StixMasterManual juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

# ---- Plugin tests (ctest) ----
juce_add_console_app(plugin_tests PRODUCT_NAME "plugin_tests")
target_sources(plugin_tests PRIVATE
    tests/plugin_tests.cpp
    plugin/PluginProcessor.cpp
    plugin/PluginEditor.cpp
    contenu/ui/Brand.cpp
    contenu/ui/Deck.cpp
    contenu/ui/Standalone.cpp)
target_include_directories(plugin_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${STIXMASTER_GENERATED})
add_dependencies(plugin_tests StixMasterCommit)
target_compile_definitions(plugin_tests PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
    JucePlugin_Name="StixMaster" JucePlugin_Desc="StixMaster" JucePlugin_Manufacturer="Contenu"
    JucePlugin_ManufacturerCode=0x436e746e JucePlugin_PluginCode=0x536d3335
    JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0
    JucePlugin_VersionCode=0x300 JucePlugin_VersionString="${PROJECT_VERSION}"
    JucePlugin_Build_Standalone=1)
target_link_libraries(plugin_tests PRIVATE StixMasterFonts StixMasterManual juce::juce_audio_utils juce::juce_recommended_config_flags)
add_test(NAME plugin_tests COMMAND plugin_tests)
