cmake_minimum_required(VERSION 3.22)
project(SliceDrift VERSION 1.1.0 LANGUAGES C CXX)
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
juce_add_plugin(SliceDrift
  PRODUCT_NAME "Slice Drift" COMPANY_NAME "Firmament" BUNDLE_ID com.slicedrift.plugin
  PLUGIN_MANUFACTURER_CODE Grcl PLUGIN_CODE Sdr1 FORMATS ${FORMATS}
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Instrument Sampler AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_AUTO_MANIFEST FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(DriftDatos SOURCES fonts/HostGrotesk-Regular.ttf fonts/HostGrotesk-Medium.ttf fonts/HostGrotesk-SemiBold.ttf)
set(FUENTES src/Processor.cpp src/Editor.cpp src/Ui.cpp src/Estira.cpp terceros/rubberband/single/RubberBandSingle.cpp)
target_sources(SliceDrift PRIVATE ${FUENTES})
target_compile_definitions(SliceDrift PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(SliceDrift PRIVATE DriftDatos juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags)
if(MINGW)
  target_link_options(SliceDrift PUBLIC -static -static-libgcc -static-libstdc++ -s)
endif()

option(DRIFT_PRUEBAS "Compila el programa de pruebas" OFF)
if(DRIFT_PRUEBAS)
  juce_add_console_app(prueba)
  target_sources(prueba PRIVATE test/prueba.cpp ${FUENTES})
  target_compile_definitions(prueba PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_DISPLAY_SPLASH_SCREEN=0 JucePlugin_Name="Slice Drift")
  target_link_libraries(prueba PRIVATE DriftDatos juce::juce_audio_utils)
endif()
