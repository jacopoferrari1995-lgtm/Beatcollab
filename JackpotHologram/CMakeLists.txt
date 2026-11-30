# JACKPOT CYBERNET HOLOGRAM: ad-lib proiettati in 3D intorno alla testa
juce_add_binary_data(HoloArt HEADER_NAME HoloArt.h NAMESPACE HoloArt SOURCES Art/Michroma-Regular.ttf Art/ChakraPetch-SemiBold.ttf Art/ShareTechMono-Regular.ttf)
set_target_properties(HoloArt PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
juce_add_plugin(JackpotHologram
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotcybernethologram"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jhol
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Cybernet Hologram")

target_sources(JackpotHologram PRIVATE Source/HoloProcessor.cpp Source/HoloEditor.cpp)
target_include_directories(JackpotHologram PRIVATE ${CMAKE_SOURCE_DIR}/Common)
target_compile_definitions(JackpotHologram PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotHologram
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo HoloArt
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(HoloTest PRODUCT_NAME "HoloTest")
  target_include_directories(HoloTest PRIVATE ${CMAKE_SOURCE_DIR}/Common)
  target_sources(HoloTest PRIVATE test/main.cpp Source/HoloProcessor.cpp Source/HoloEditor.cpp)
  target_compile_definitions(HoloTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotHologram")
  target_link_libraries(HoloTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo HoloArt)
endif()
