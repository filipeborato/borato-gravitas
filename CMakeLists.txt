cmake_minimum_required(VERSION 3.22)

project(BoratoGravitas VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GRAVITAS_FETCH_JUCE "Download JUCE if it is not found locally" OFF)
option(GRAVITAS_COPY_PLUGIN_AFTER_BUILD "Copy the built plugin to the system plugin folder after build" OFF)
set(GRAVITAS_JUCE_SOURCE_DIR "" CACHE PATH "Path to a JUCE source checkout")

# ----------------------------------------------------------------------------
# Locate JUCE. Mirrors the borato-eq strategy: prefer a local checkout
# (C:/JUCE on this machine), fall back to find_package, then optionally fetch.
# ----------------------------------------------------------------------------
if(NOT GRAVITAS_JUCE_SOURCE_DIR AND EXISTS "C:/JUCE/CMakeLists.txt")
    set(GRAVITAS_JUCE_SOURCE_DIR "C:/JUCE")
endif()

if(GRAVITAS_JUCE_SOURCE_DIR AND EXISTS "${GRAVITAS_JUCE_SOURCE_DIR}/CMakeLists.txt")
    set(JUCE_BUILD_HELPER_TOOLS OFF CACHE BOOL "Bootstrap JUCE helper tools at configure time" FORCE)
    add_subdirectory("${GRAVITAS_JUCE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/juce" EXCLUDE_FROM_ALL)
else()
    find_package(JUCE CONFIG QUIET)
    if(NOT JUCE_FOUND)
        if(NOT GRAVITAS_FETCH_JUCE)
            message(FATAL_ERROR "JUCE not found. Set GRAVITAS_JUCE_SOURCE_DIR/JUCE_DIR/CMAKE_PREFIX_PATH or enable GRAVITAS_FETCH_JUCE.")
        endif()

        include(FetchContent)
        FetchContent_Declare(
            juce
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.12
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(juce)
    endif()
endif()

# JUCE 8's Windows resource helper may be emitted as the literal command
# "juce::juceaide" by the VS generator in this environment. Redefine the helper
# locally so the generated project uses the resolved executable path.
if(WIN32)
    function(_juce_add_resources_rc source_target dest_target)
        if(NOT TARGET ${source_target}_rc_lib)
            get_target_property(juce_library_code ${source_target} JUCE_GENERATED_SOURCES_DIRECTORY)
            get_target_property(input_info_file ${source_target} JUCE_INFO_FILE)
            get_target_property(generated_icon ${source_target} JUCE_ICON_FILE)

            set(dependency)
            if(generated_icon)
                set(dependency DEPENDS "${generated_icon}")
            endif()

            set(resource_rc_file "${juce_library_code}/${source_target}_resources.rc")

            add_custom_command(OUTPUT "${resource_rc_file}"
                COMMAND "$<TARGET_FILE:juce::juceaide>" rcfile "${input_info_file}" "${resource_rc_file}"
                ${dependency}
                VERBATIM)

            add_library(${source_target}_rc_lib OBJECT "${resource_rc_file}")
        endif()

        target_link_libraries(${dest_target} PRIVATE ${source_target}_rc_lib)
    endfunction()
endif()

# CLAP support via clap-juce-extensions
include(FetchContent)
FetchContent_Declare(
    clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG main
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(clap-juce-extensions)

juce_add_plugin(BoratoGravitas
    COMPANY_NAME "Borato Company"
    BUNDLE_ID com.boratocompany.boratogravitas
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${GRAVITAS_COPY_PLUGIN_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE Bora
    PLUGIN_CODE BqGr
    FORMATS AU VST3
    PRODUCT_NAME "BORATO GRAVITAS"
)

clap_juce_extensions_plugin(TARGET BoratoGravitas CLAP_ID "com.boratocompany.boratogravitas" CLAP_FEATURES "audio-effect" "compressor" "dynamics")


juce_generate_juce_header(BoratoGravitas)

# Domain source lists, each owned by one workstream so the DSP and GUI efforts
# never edit the same CMake file in parallel.
include(${CMAKE_CURRENT_SOURCE_DIR}/Source/dsp/Sources.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/Sources.cmake)

target_sources(BoratoGravitas
    PRIVATE
        # Core / shared contract (frozen during the parallel build-out).
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginParameters.cpp
        Source/PluginParameters.h
        Source/PresetManager.cpp
        Source/PresetManager.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/MeterState.h
        # Per-domain sources.
        ${GRAVITAS_DSP_SOURCES}
        ${GRAVITAS_UI_SOURCES}
)

target_include_directories(BoratoGravitas
    PRIVATE
        Source
)

target_link_libraries(BoratoGravitas
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(BoratoGravitas
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if(MSVC)
    target_compile_options(BoratoGravitas PRIVATE /W4 /permissive- /wd4244 /wd4267)
else()
    target_compile_options(BoratoGravitas PRIVATE -Wall -Wextra -Wpedantic)
endif()
