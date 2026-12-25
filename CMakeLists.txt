cmake_minimum_required(VERSION 3.22)

# macOS : un seul binaire universel (Apple Silicon + Intel)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

project(Noize VERSION 3.4.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Windows : aucun redistribuable Visual C++ a installer
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(NOIZE_TOOLS "Outil de captures et de controle (Linux)" OFF)

if(NOT DEFINED JUCE_DIR AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
  set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
endif()
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.15.zip DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(NoizeAssets SOURCES
  assets/background.png assets/toggle_strip.png assets/fs_refl.png
  assets/knob_couronne.png assets/knob_centre.png assets/knob_indicateur.png assets/knob_reflet.png
  assets/knob_petit_centre.png assets/knob_petit_indicateur.png assets/knob_petit_reflet.png
  assets/NineHandsLogoWhite.svg assets/Poppins-Regular.ttf assets/Poppins-Medium.ttf assets/Poppins-Bold.ttf)
set_target_properties(NoizeAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

juce_add_plugin(Noize
  VERSION ${PROJECT_VERSION}
  COMPANY_NAME "Nine Hands DSP"
  PLUGIN_MANUFACTURER_CODE Wiga
  PLUGIN_CODE WgNz
  BUNDLE_ID com.ninehandsdsp.noize
  FORMATS VST3
  VST3_CATEGORIES Fx "Pitch Shift"
  PRODUCT_NAME "Noize"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Noize PRIVATE PluginProcessor.cpp PluginEditor.cpp)
if(APPLE)
  target_sources(Noize PRIVATE WindowMinSize.mm)
  target_link_libraries(Noize PRIVATE "-framework Cocoa")
else()
  target_sources(Noize PRIVATE WindowMinSize.cpp)
endif()
if(WIN32)
  target_link_libraries(Noize PRIVATE comctl32 user32)
endif()
if(MSVC)
  target_compile_options(Noize PRIVATE /utf-8)
endif()
target_compile_definitions(Noize PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Noize PRIVATE NoizeAssets juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(NOIZE_TOOLS)
  juce_add_console_app(NoizeCheck PRODUCT_NAME "NoizeCheck")
  target_sources(NoizeCheck PRIVATE tools/check.cpp PluginProcessor.cpp PluginEditor.cpp WindowMinSize.cpp)
  target_include_directories(NoizeCheck PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_definitions(NoizeCheck PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Noize" JucePlugin_Build_VST3=0 JucePlugin_VersionString="${PROJECT_VERSION}")
  target_link_libraries(NoizeCheck PRIVATE NoizeAssets juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
