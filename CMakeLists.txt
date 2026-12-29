cmake_minimum_required(VERSION 3.22)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(YinYangRiseCut VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(DSP Source/DSP/FilterEngine.cpp Source/DSP/NoiseGenerator.cpp Source/DSP/PitchProcessor.cpp
        Source/DSP/RiseEngine.cpp Source/DSP/CutEngine.cpp)

enable_testing()
add_executable(dsp_tests tests/dsp_tests.cpp ${DSP})
add_test(NAME dsp COMMAND dsp_tests)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(YinYangRiseCut
  PRODUCT_NAME "YINYANG RISE CUT"
  COMPANY_NAME "YIN YANG MUSIK"
  BUNDLE_ID com.yinyangmusik.risecut
  PLUGIN_MANUFACTURER_CODE Yymk
  PLUGIN_CODE Yyrc
  FORMATS VST3 Standalone
  VST3_CATEGORIES Fx
  IS_SYNTH FALSE)

target_sources(YinYangRiseCut PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp ${DSP})
target_compile_definitions(YinYangRiseCut PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(YinYangRiseCut
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
