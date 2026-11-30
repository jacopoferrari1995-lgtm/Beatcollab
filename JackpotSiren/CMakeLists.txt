# JACKPOT CYBERNET SIREN: riser, sirene, impatti e drop intonati e a tempo (strumento)
juce_add_binary_data(SirenArt HEADER_NAME SirenArt.h NAMESPACE SirenArt SOURCES Art/Bungee-Regular.ttf Art/DotGothic16-Regular.ttf Art/Rajdhani-Bold.ttf)
set_target_properties(SirenArt PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
juce_add_plugin(JackpotSiren
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotcybernetsiren"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jsrn
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  VST3_CATEGORIES Instrument Synth
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Cybernet Siren")

target_sources(JackpotSiren PRIVATE Source/SirenProcessor.cpp Source/SirenEditor.cpp)
target_include_directories(JackpotSiren PRIVATE ${CMAKE_SOURCE_DIR}/Common)
target_compile_definitions(JackpotSiren PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotSiren
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo SirenArt
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(SirenTest PRODUCT_NAME "SirenTest")
  target_include_directories(SirenTest PRIVATE ${CMAKE_SOURCE_DIR}/Common)
  target_sources(SirenTest PRIVATE test/main.cpp Source/SirenProcessor.cpp Source/SirenEditor.cpp)
  target_compile_definitions(SirenTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotSiren")
  target_link_libraries(SirenTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo SirenArt)
endif()
