# JACKPOT CYBERNET OVERCLOCK: drum acid sequencer cyberpunk (groove, forma con implosioni ed esplosioni, glitch, synth acido)
juce_add_binary_data(OcArt HEADER_NAME OcArt.h NAMESPACE OcArt SOURCES Art/bg.jpg)
set_target_properties(OcArt PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
juce_add_plugin(JackpotOverclock
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotoverclock"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jocl
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Drum
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Cybernet Overclock")

target_sources(JackpotOverclock PRIVATE Source/OcDsp.cpp Source/OcGen.cpp Source/OcProcessor.cpp Source/OcEditor.cpp ${CMAKE_SOURCE_DIR}/JackpotPad/Source/SampleScan.cpp)
target_include_directories(JackpotOverclock PRIVATE ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotPad/Source)
target_compile_definitions(JackpotOverclock PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotOverclock
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo OcArt
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(OcTest PRODUCT_NAME "OcTest")
  target_include_directories(OcTest PRIVATE ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotPad/Source)
  target_sources(OcTest PRIVATE test/main.cpp Source/OcDsp.cpp Source/OcGen.cpp Source/OcProcessor.cpp Source/OcEditor.cpp ${CMAKE_SOURCE_DIR}/JackpotPad/Source/SampleScan.cpp)
  target_compile_definitions(OcTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotOverclock")
  target_link_libraries(OcTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo OcArt)
endif()
