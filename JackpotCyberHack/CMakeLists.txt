# JACKPOT CYBERNET CYBER HACK: 16 nodi a tempo da violare con exploit (stutter, reverse, crush, stop...)
juce_add_binary_data(HackArt HEADER_NAME HackArt.h NAMESPACE HackArt SOURCES Art/VT323-Regular.ttf Art/ShareTechMono-Regular.ttf Art/ChakraPetch-SemiBold.ttf)
set_target_properties(HackArt PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
juce_add_plugin(JackpotCyberHack
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotcybernetcyberhack"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jhck
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Cybernet Cyber Hack")

target_sources(JackpotCyberHack PRIVATE Source/HackProcessor.cpp Source/HackEditor.cpp)
target_include_directories(JackpotCyberHack PRIVATE ${CMAKE_SOURCE_DIR}/Common)
target_compile_definitions(JackpotCyberHack PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotCyberHack
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo HackArt
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(HackTest PRODUCT_NAME "HackTest")
  target_include_directories(HackTest PRIVATE ${CMAKE_SOURCE_DIR}/Common)
  target_sources(HackTest PRIVATE test/main.cpp Source/HackProcessor.cpp Source/HackEditor.cpp)
  target_compile_definitions(HackTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotCyberHack")
  target_link_libraries(HackTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo HackArt)
endif()
