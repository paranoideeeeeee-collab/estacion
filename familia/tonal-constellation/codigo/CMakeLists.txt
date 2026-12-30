cmake_minimum_required(VERSION 3.22)
project(TonalConstellation VERSION 1.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(JUCE_DIR_LOCAL "" CACHE PATH "Carpeta de JUCE 7.0.12 (opcional; si falta se descarga)")
if(JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} juce EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 7.0.12 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()
juce_add_plugin(TonalConstellation
  PRODUCT_NAME "Tonal Constellation" PLUGIN_NAME "Tune Constellation" DESCRIPTION "Tune Constellation" COMPANY_NAME "Firmament" BUNDLE_ID com.tonalconstellation.plugin
  PLUGIN_MANUFACTURER_CODE Grcl PLUGIN_CODE Tcn1 FORMATS ${FORMATS}
  IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Fx "Pitch Shift" AU_MAIN_TYPE kAudioUnitType_MusicEffect
  MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "Tonal Constellation necesita oir tu entrada de audio"
  VST3_AUTO_MANIFEST FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(TonalFonts SOURCES fonts/HostGrotesk-Regular.ttf fonts/HostGrotesk-Medium.ttf fonts/HostGrotesk-SemiBold.ttf)
target_sources(TonalConstellation PRIVATE src/Processor.cpp src/Editor.cpp src/Notes.cpp src/Reaper.cpp)
target_compile_definitions(TonalConstellation PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(TonalConstellation PRIVATE TonalFonts juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags)
if(MINGW)
  target_link_options(TonalConstellation PUBLIC -static -static-libgcc -static-libstdc++ -s)
endif()

option(TONAL_PRUEBAS "Compila el programa de pruebas" OFF)
if(TONAL_PRUEBAS)
  juce_add_console_app(prueba)
  target_sources(prueba PRIVATE test/prueba.cpp src/Processor.cpp src/Editor.cpp src/Notes.cpp src/Reaper.cpp)
  target_compile_definitions(prueba PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JucePlugin_Name="Tune Constellation")
  target_link_libraries(prueba PRIVATE TonalFonts juce::juce_audio_utils)
endif()
