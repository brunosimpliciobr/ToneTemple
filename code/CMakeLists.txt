cmake_minimum_required(VERSION 3.22)
project(ToneTemple VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()
# Runtime do MSVC estático: o usuário final não precisa instalar o Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(JUCE_PATH "" CACHE PATH "Pasta local do JUCE (opcional)")
if(JUCE_PATH)
  add_subdirectory(${JUCE_PATH} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 91ad83ae34a81e0833b1a2b0866f54846370ae53) # 8.0.15
  FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(ToneTemple
  COMPANY_NAME "ToneTemple"
  PLUGIN_MANUFACTURER_CODE Ttmp
  PLUGIN_CODE Ttm1
  FORMATS VST3 Standalone
  PRODUCT_NAME "ToneTemple"
  VST3_CATEGORIES Fx Distortion
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "ToneTemple precisa da entrada de áudio para processar o instrumento."
  COPY_PLUGIN_AFTER_BUILD FALSE)

set(TT_SOURCES src/PluginProcessor.cpp src/PluginEditor.cpp)
set(TT_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 "$<$<PLATFORM_ID:Windows>:JUCE_ASIO=1>")

target_sources(ToneTemple PRIVATE ${TT_SOURCES})
target_compile_definitions(ToneTemple PUBLIC ${TT_DEFS})
target_link_libraries(ToneTemple
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

option(TT_TESTS "Compilar os testes de áudio" ON)
if(TT_TESTS)
  enable_testing()
  juce_add_console_app(ToneTempleTests)
  target_sources(ToneTempleTests PRIVATE tests/Tests.cpp ${TT_SOURCES})
  target_compile_definitions(ToneTempleTests PRIVATE ${TT_DEFS})
  target_link_libraries(ToneTempleTests PRIVATE juce::juce_audio_utils juce::juce_dsp
                        juce::juce_recommended_config_flags)
  add_test(NAME dsp COMMAND ToneTempleTests)
endif()
