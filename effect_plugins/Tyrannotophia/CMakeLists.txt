juce_add_plugin(Tyrannotophia
    VERSION 0.1.0
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.tyrannotophia
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE TyDa
    PRODUCT_NAME "Tyrannotophia"
    PLUGIN_NAME "Amp-Tyrannotophia"
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

# JUCE uses the standalone app name as a Windows settings directory.
# Keep existing standalone settings independent of the VST3 display name.
if(WIN32)
    get_target_property(wrapper_defs Tyrannotophia INTERFACE_COMPILE_DEFINITIONS)
    set_property(TARGET Tyrannotophia PROPERTY INTERFACE_COMPILE_DEFINITIONS
        "$<FILTER:${wrapper_defs},EXCLUDE,^JucePlugin_Name=>")
    target_compile_definitions(Tyrannotophia INTERFACE
        JucePlugin_Name="$<IF:$<STREQUAL:$<TARGET_PROPERTY:NAME>,Tyrannotophia_Standalone>,Tyrannotophia,$<TARGET_PROPERTY:Tyrannotophia,JUCE_PLUGIN_NAME>>")
endif()

target_sources(Tyrannotophia PRIVATE Source/Processor.cpp Source/Editor.cpp
    Source/Processor.h Source/Parameters.h Source/Amp.h Source/Cabinet.h Source/Hardware.h)
target_compile_features(Tyrannotophia PRIVATE cxx_std_20)
target_compile_definitions(Tyrannotophia PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Tyrannotophia PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

option(TYRANNOTOPHIA_TESTS "Build processor and VST3 checks" OFF)
if(TYRANNOTOPHIA_TESTS)
    add_executable(TyrannoChecks Tests/Checks.cpp)
    target_compile_features(TyrannoChecks PRIVATE cxx_std_20)
    target_link_libraries(TyrannoChecks PRIVATE Tyrannotophia)
    target_include_directories(TyrannoChecks PRIVATE $<TARGET_PROPERTY:Tyrannotophia,INCLUDE_DIRECTORIES>)
    target_compile_definitions(TyrannoChecks PRIVATE $<TARGET_PROPERTY:Tyrannotophia,COMPILE_DEFINITIONS>)

    juce_add_console_app(TyrannoHost VERSION 0.1.0 PRODUCT_NAME TyrannoHost)
    target_sources(TyrannoHost PRIVATE Tests/Host.cpp)
    target_compile_features(TyrannoHost PRIVATE cxx_std_20)
    target_compile_definitions(TyrannoHost PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(TyrannoHost PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()

if(MSVC)
    foreach(t Tyrannotophia TyrannoChecks TyrannoHost)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /MP5 /utf-8)
        endif()
    endforeach()
endif()
