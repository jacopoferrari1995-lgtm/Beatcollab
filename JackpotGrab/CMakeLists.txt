juce_add_plugin(JackpotGrab
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotgrab"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jgrb
  AU_MAIN_TYPE kAudioUnitType_Effect
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Grab")

target_sources(JackpotGrab PRIVATE Source/GrabProcessor.cpp Source/GrabEditor.cpp)
target_include_directories(JackpotGrab PRIVATE ${CMAKE_SOURCE_DIR}/Common)
target_compile_definitions(JackpotGrab PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotGrab
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(GrabTest PRODUCT_NAME "GrabTest")
  target_include_directories(GrabTest PRIVATE ${CMAKE_SOURCE_DIR}/Common)
  target_sources(GrabTest PRIVATE test/main.cpp Source/GrabProcessor.cpp Source/GrabEditor.cpp)
  target_compile_definitions(GrabTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotGrab")
  target_link_libraries(GrabTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo)
endif()
