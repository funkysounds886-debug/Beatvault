cmake_minimum_required(VERSION 3.22)
project(FUNKYSOUNDSS_Melody_Gen VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(FUNKYSOUNDSS_Melody_Gen
  COMPANY_NAME "FUNKYSOUNDSS"
  BUNDLE_ID "com.funkysoundss.melodygen"
  PLUGIN_MANUFACTURER_CODE FkSs
  PLUGIN_CODE FkM1
  FORMATS VST3 Standalone
  PRODUCT_NAME "FUNKYSOUNDSS MELODY GEN"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(FUNKYSOUNDSS_Melody_Gen)

target_sources(FUNKYSOUNDSS_Melody_Gen PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_features(FUNKYSOUNDSS_Melody_Gen PRIVATE cxx_std_17)
target_compile_definitions(FUNKYSOUNDSS_Melody_Gen PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(FUNKYSOUNDSS_Melody_Gen PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags
         juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)
