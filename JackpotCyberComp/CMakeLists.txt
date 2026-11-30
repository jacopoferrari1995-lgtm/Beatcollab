# JACKPOT CYBERNET STUDIO COMP: lo stesso motore di Studio Comp (sorgenti condivisi) con l'interfaccia del vicolo al neon
juce_add_binary_data(AlleyArt HEADER_NAME AlleyArt.h NAMESPACE AlleyArt SOURCES Art/Monoton-Regular.ttf Art/Bungee-Regular.ttf Art/Rajdhani-Bold.ttf Art/DotGothic16-Regular.ttf)
set_target_properties(AlleyArt PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
juce_add_plugin(JackpotCyberComp
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotcybernetstudiocomp"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jcyc
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx Dynamics
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Cybernet Studio Comp")
target_sources(JackpotCyberComp PRIVATE ${CMAKE_SOURCE_DIR}/JackpotComp/Source/CompProcessor.cpp Source/AlleyEditor.cpp)
target_include_directories(JackpotCyberComp PRIVATE ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotComp/Source Source)
target_compile_definitions(JackpotCyberComp PUBLIC COMP_CYBER=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotCyberComp
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo AlleyArt
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(AlleyTest PRODUCT_NAME "AlleyTest")
  target_include_directories(AlleyTest PRIVATE ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotComp/Source Source)
  target_sources(AlleyTest PRIVATE test/main.cpp ${CMAKE_SOURCE_DIR}/JackpotComp/Source/CompProcessor.cpp Source/AlleyEditor.cpp)
  target_compile_definitions(AlleyTest PRIVATE COMP_CYBER=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotCyberComp")
  target_link_libraries(AlleyTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo AlleyArt)
endif()
