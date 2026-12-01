juce_add_plugin(JackpotMixRadarVox
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotmixradarvox"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jmrv
  VST3_CATEGORIES Fx Analyzer
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Mix Radar Voce")

target_sources(JackpotMixRadarVox PRIVATE Source/VxProcessor.cpp Source/VxEditor.cpp)
target_include_directories(JackpotMixRadarVox PRIVATE ${CMAKE_SOURCE_DIR}/Common)
target_compile_definitions(JackpotMixRadarVox PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotMixRadarVox
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(VxTest PRODUCT_NAME "VxTest")
  target_include_directories(VxTest PRIVATE ${CMAKE_SOURCE_DIR}/Common)
  target_sources(VxTest PRIVATE test/main.cpp Source/VxProcessor.cpp Source/VxEditor.cpp)
  target_compile_definitions(VxTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotMixRadarVox")
  target_link_libraries(VxTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo)
endif()
