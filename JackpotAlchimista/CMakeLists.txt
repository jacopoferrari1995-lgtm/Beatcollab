juce_add_plugin(JackpotAlchimista
  COMPANY_NAME "Jackpot.wav"
  BUNDLE_ID "com.jackpotwav.jackpotalchimista"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE Jkpt
  PLUGIN_CODE Jalx
  AU_MAIN_TYPE kAudioUnitType_Effect
  FORMATS ${JP_FORMATS} VST3
  PRODUCT_NAME "Jackpot Alchimista")

set(ALC_INC ${CMAKE_SOURCE_DIR}/Common ${CMAKE_SOURCE_DIR}/JackpotMix/Source ${CMAKE_SOURCE_DIR}/JackpotButter/Source ${CMAKE_SOURCE_DIR}/JackpotComp/Source
  ${CMAKE_SOURCE_DIR}/JackpotClip/Source ${CMAKE_SOURCE_DIR}/JackpotTube/Source ${CMAKE_SOURCE_DIR}/JackpotAlter/Source
  ${CMAKE_SOURCE_DIR}/JackpotMotion/Source ${CMAKE_SOURCE_DIR}/JackpotMaster/Source)
set(ALC_SRC ${CMAKE_SOURCE_DIR}/JackpotMix/Source/MixModules.cpp Source/AlCatalog.cpp Source/AlPresets.cpp Source/AlProcessor.cpp Source/AlEditor.cpp)

target_sources(JackpotAlchimista PRIVATE ${ALC_SRC})
target_include_directories(JackpotAlchimista PRIVATE ${ALC_INC})
target_compile_definitions(JackpotAlchimista PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(JackpotAlchimista
  PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(J60_TEST)
  juce_add_console_app(AxTest PRODUCT_NAME "AxTest")
  target_include_directories(AxTest PRIVATE ${ALC_INC})
  target_sources(AxTest PRIVATE test/main.cpp ${ALC_SRC})
  target_compile_definitions(AxTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="JackpotAlchimista")
  target_link_libraries(AxTest PRIVATE juce::juce_audio_utils juce::juce_dsp JackpotFonts JackpotNeo)
endif()
