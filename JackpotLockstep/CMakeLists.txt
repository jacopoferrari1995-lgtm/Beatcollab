juce_add_plugin(JackpotLockstep
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotlockstep"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jlck
  AU_MAIN_TYPE kAudioUnitType_Effect
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Lockstep")

set(LK_SRC Source/LockProcessor.cpp Source/LockEditor.cpp)
target_sources(JackpotLockstep PRIVATE ${LK_SRC})
target_include_directories(JackpotLockstep PRIVATE ${CMAKE_SOURCE_DIR}/Common)
target_compile_definitions(JackpotLockstep PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotLockstep
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(LockTest PRODUCT_NAME "LockTest")
  target_include_directories(LockTest PRIVATE ${CMAKE_SOURCE_DIR}/Common)
  target_sources(LockTest PRIVATE test/main.cpp ${LK_SRC})
  target_compile_definitions(LockTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotLockstep")
  target_link_libraries(LockTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo)
  juce_add_console_app(LockDsp PRODUCT_NAME "LockDsp")
  target_sources(LockDsp PRIVATE test/dsp.cpp)
  target_compile_definitions(LockDsp PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(LockDsp PRIVATE juce::juce_audio_formats juce::juce_dsp)
endif()
