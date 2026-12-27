cmake_minimum_required(VERSION 3.22)
project(SyrupClone VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")

include(FetchContent)

FetchContent_Declare(
  JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.12
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(SYRUP_SOURCES
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/Dsp.cpp
)

set(SYRUP_LIBS
  juce::juce_audio_processors
  juce::juce_audio_formats
  juce::juce_audio_utils
  juce::juce_gui_basics
  juce::juce_recommended_config_flags
)

set(SYRUP_DEFINES
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_MODAL_LOOPS_PERMITTED=1
  JUCE_DISPLAY_SPLASH_SCREEN=0
)

# --- Syrup Riser clone -------------------------------------------------------
juce_add_plugin(SyrupRiser
  COMPANY_NAME "TuffChin Records"
  BUNDLE_ID "com.tuffchinrecords.syrupclone.riser"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Tchn
  PLUGIN_CODE SyrR
  FORMATS AU VST3 Standalone
  PRODUCT_NAME "Syrup Riser Clone"
)

target_sources(SyrupRiser PRIVATE ${SYRUP_SOURCES})
target_compile_definitions(SyrupRiser PRIVATE ${SYRUP_DEFINES} SYRUP_MODE=0)
target_link_libraries(SyrupRiser PRIVATE ${SYRUP_LIBS})

# --- Syrup Stutter clone -----------------------------------------------------
juce_add_plugin(SyrupStutter
  COMPANY_NAME "TuffChin Records"
  BUNDLE_ID "com.tuffchinrecords.syrupclone.stutter"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Tchn
  PLUGIN_CODE SyrS
  FORMATS AU VST3 Standalone
  PRODUCT_NAME "Syrup Stutter Clone"
)

target_sources(SyrupStutter PRIVATE ${SYRUP_SOURCES})
target_compile_definitions(SyrupStutter PRIVATE ${SYRUP_DEFINES} SYRUP_MODE=1)
target_link_libraries(SyrupStutter PRIVATE ${SYRUP_LIBS})
