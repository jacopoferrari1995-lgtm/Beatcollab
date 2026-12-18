# JACKPOT PIANO: generatore MIDI di parti di pianoforte (accordi, arpeggi, due mani, melodia) con pianoforte interno per ascoltare
juce_add_plugin(JackpotPiano
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotpiano"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jpno
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Generator
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Piano")
target_sources(JackpotPiano PRIVATE Source/PianoProcessor.cpp Source/PianoEditor.cpp)
# la teoria (scale, accordi, giri, mood, groove) viene da Guitar
target_include_directories(JackpotPiano PRIVATE ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotGuitar/Source)
target_compile_definitions(JackpotPiano PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotPiano
  PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats JackpotFonts JackpotNeo
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(PianoTest PRODUCT_NAME "PianoTest")
  target_include_directories(PianoTest PRIVATE ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotGuitar/Source)
  target_sources(PianoTest PRIVATE test/main.cpp Source/PianoProcessor.cpp Source/PianoEditor.cpp)
  target_compile_definitions(PianoTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotPiano")
  target_link_libraries(PianoTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats JackpotFonts JackpotNeo)
endif()
