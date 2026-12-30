cmake_minimum_required(VERSION 3.22)
project(MutantQuasar VERSION 1.1.0 LANGUAGES C CXX)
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
juce_add_plugin(MutantQuasar
  PRODUCT_NAME "Mutant Quasar" PLUGIN_NAME "Destroy Quasar" DESCRIPTION "Destroy Quasar" COMPANY_NAME "Firmament" BUNDLE_ID com.mutantquasar.plugin
  PLUGIN_MANUFACTURER_CODE Grcl PLUGIN_CODE Mqz1 FORMATS ${FORMATS}
  IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Fx Distortion AU_MAIN_TYPE kAudioUnitType_MusicEffect
  VST3_AUTO_MANIFEST FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(QuasarDatos SOURCES fonts/HostGrotesk-Regular.ttf fonts/HostGrotesk-Medium.ttf fonts/HostGrotesk-SemiBold.ttf)
set(FUENTES src/Processor.cpp src/Editor.cpp src/Ui.cpp)
target_sources(MutantQuasar PRIVATE ${FUENTES})
target_compile_definitions(MutantQuasar PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(MutantQuasar PRIVATE QuasarDatos juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags)
if(MINGW)
  target_link_options(MutantQuasar PUBLIC -static -static-libgcc -static-libstdc++ -s)
endif()

option(QUASAR_PRUEBAS "Compila el programa de pruebas" OFF)
if(QUASAR_PRUEBAS)
  juce_add_console_app(prueba)
  target_sources(prueba PRIVATE test/prueba.cpp ${FUENTES})
  target_compile_definitions(prueba PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JucePlugin_Name="Destroy Quasar")
  target_link_libraries(prueba PRIVATE QuasarDatos juce::juce_audio_utils)
endif()
