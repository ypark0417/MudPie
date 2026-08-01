cmake_minimum_required(VERSION 3.22)
project(MudPie VERSION 0.0.1)
# set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(JUCE)                    # If you've put JUCE in a subdirectory called JUCE

juce_add_plugin(MudPie

    PLUGIN_MANUFACTURER_CODE yunH               # A four-character manufacturer id with at least one upper-case character
    PLUGIN_CODE mudP                            # A unique four-character plugin id with exactly one upper-case character
                                                # GarageBand 10.3 requires the first letter to be upper-case, and the remaining letters to be lower-case
    FORMATS AU VST3 Standalone                  # The formats to build. Other valid formats are: AAX Unity VST AU AUv3
    PRODUCT_NAME "MudPie"                       # The name of the final executable, which can differ from the target name
    NEEDS_WEB_BROWSER FALSE                     # Set to TRUE if you need to use webviews
    NEEDS_CURL FALSE
)                           # Set to TRUE if you need to use curl

juce_generate_juce_header(MudPie)

target_sources(MudPie
    PRIVATE
        PluginEditor.cpp
        PluginProcessor.cpp
)

target_compile_definitions(MudPie
    PUBLIC
        # JUCE_WEB_BROWSER and JUCE_USE_CURL would be on by default, but you might not need them.
        JUCE_WEB_BROWSER=0  # If you remove this, add `NEEDS_WEB_BROWSER TRUE` to the `juce_add_plugin` call
        JUCE_USE_CURL=0     # If you remove this, add `NEEDS_CURL TRUE` to the `juce_add_plugin` call
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(MudPie
    PRIVATE
        # AudioPluginData           # If we'd created a binary data target, we'd link to it here
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_audio_processors
        juce::juce_audio_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# automate plugin scanning in the AudioPluginHost (Mac specific)
# ---- Install built plug-ins to user folders (macOS) ----
if(APPLE)
    # VST3
    set(VST3_USER_DIR "$ENV{HOME}/Library/Audio/Plug-Ins/VST3")
    add_custom_command(TARGET MudPie_VST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${VST3_USER_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "$<TARGET_BUNDLE_DIR:MudPie_VST3>"
                "${VST3_USER_DIR}/MudPie.vst3"
        COMMENT "Installing MudPie.vst3 to ${VST3_USER_DIR}"
    )

    # AU (Component)
    set(AU_USER_DIR "$ENV{HOME}/Library/Audio/Plug-Ins/Components")
    add_custom_command(TARGET MudPie_AU POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${AU_USER_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "$<TARGET_BUNDLE_DIR:MudPie_AU>"
                "${AU_USER_DIR}/MudPie.component"
        COMMENT "Installing MudPie.component to ${AU_USER_DIR}"
    )
endif()

# ---- Add JUCE's AudioPluginHost and make it depend on your plug-in ----
# Path to the example host inside the JUCE repo you added above
add_subdirectory("${CMAKE_SOURCE_DIR}/JUCE/extras/AudioPluginHost"
                 "${CMAKE_BINARY_DIR}/AudioPluginHost")

# Build the plug-in before running the host so the latest bundle is installed
add_dependencies(AudioPluginHost MudPie_VST3 MudPie_AU)


# (Optional) pass a .filtergraph when launching from an IDE
set(HOST_GRAPH "${CMAKE_SOURCE_DIR}/MudPie.filtergraph" CACHE FILEPATH "")
set_property(TARGET AudioPluginHost PROPERTY VS_DEBUGGER_COMMAND_ARGUMENTS "${HOST_GRAPH}")