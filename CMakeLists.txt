cmake_minimum_required(VERSION 3.22)

# macOS build settings. These must be set before project().
# Universal binary (Apple Silicon + Intel) so the same build runs on the M4 Mac mini
# and on the Intel Mac. Deployment target 11.0 = macOS Big Sur or newer.
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build for Apple Silicon and Intel")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(StrangeDrift VERSION 0.1.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(STRANGEDRIFT_BUILD_PLUGIN "Build the AU/VST3 plugin (needs JUCE)" ON)
option(STRANGEDRIFT_BUILD_TESTS  "Build the engine self-tests" ON)

if(STRANGEDRIFT_BUILD_TESTS)
    enable_testing()
endif()

# 1) The engine: plain C++, no plugin framework (the three chaos circuits, blend and the smooth CC stream).
add_subdirectory(engine)

# 2) The plugin wrapper and the panel (JUCE).
if(STRANGEDRIFT_BUILD_PLUGIN)
    include(FetchContent)
    if(DEFINED STRANGEDRIFT_JUCE_DIR)
        add_subdirectory(${STRANGEDRIFT_JUCE_DIR} juce EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(
            JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG        8.0.17-security
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(JUCE)
    endif()
    # The panel's fonts (built into the plugin so it looks and measures the same on every Mac and in the checks).
    juce_add_binary_data(DriftFonts
        HEADER_NAME DriftFontData.h
        NAMESPACE   DriftFontData
        SOURCES
            plugin/Fonts/SpaceGrotesk-Regular.ttf
            plugin/Fonts/SpaceGrotesk-Medium.ttf
            plugin/Fonts/Marcellus-Regular.ttf
    )
    add_subdirectory(plugin)
endif()
