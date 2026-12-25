cmake_minimum_required(VERSION 3.22)
project(adLEuclideanDevice VERSION 0.4.64 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Both the visible GUI version and the VST3 version come from PROJECT_VERSION.
set(ADL_DISPLAY_VERSION "V${PROJECT_VERSION}")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/adLReleaseVersion.h"
    @ONLY
)

set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/deps/JUCE" CACHE PATH "Path to the JUCE source directory")
if(EXISTS "${JUCE_PATH}/CMakeLists.txt")
    add_subdirectory("${JUCE_PATH}" "${CMAKE_CURRENT_BINARY_DIR}/juce")
else()
    find_package(JUCE CONFIG REQUIRED)
endif()

option(ADL_BUILD_LV2 "Build LV2 wrapper" ON)
option(ADL_BUILD_AU "Build experimental macOS Audio Unit wrapper" ${APPLE})
option(ADL_BUILD_CLAP "Build CLAP wrapper" ON)
option(ADL_BUILD_STANDALONE "Build experimental Standalone wrapper (no internal transport yet)" ON)
set(CLAP_JUCE_EXTENSIONS_PATH "${CMAKE_CURRENT_SOURCE_DIR}/deps/clap-juce-extensions" CACHE PATH "Path to clap-juce-extensions")
set(ADL_FORMATS VST3)
if(ADL_BUILD_STANDALONE)
    list(APPEND ADL_FORMATS Standalone)
endif()
if(ADL_BUILD_LV2)
    list(APPEND ADL_FORMATS LV2)
endif()
if(ADL_BUILD_AU AND APPLE)
    list(APPEND ADL_FORMATS AU)
endif()

juce_add_plugin(adLEuclideanDevice
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/Assets/Main/AppIcon.png"
    COMPANY_NAME "adLAudioLab"
    BUNDLE_ID "com.adlaudiolab.adleuclideandevice"
    PLUGIN_MANUFACTURER_CODE AdLa
    PLUGIN_CODE EuD1
    PRODUCT_NAME "adLEuclideanDevice"
    VERSION ${PROJECT_VERSION}
    FORMATS ${ADL_FORMATS}
    LV2URI "https://github.com/adLAudioLab/adLEuclideanDevice"
    IS_SYNTH FALSE
    IS_MIDI_EFFECT FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

if(MSVC)
    target_compile_options(adLEuclideanDevice PRIVATE /utf-8)
endif()

# PNG assets are embedded by JUCE at build time.
juce_add_binary_data(adLFacadeAssets
    HEADER_NAME FacadeAssets.h
    NAMESPACE adlFacadeAssets
    SOURCES
        Source/Assets/Main/PopupWhite.png
        Source/Assets/Main/PopupBlack.png
        Source/Assets/Main/WhiteFacade.png
        Source/Assets/Main/BlackFacade.png
        Source/Assets/Main/MainFrame.png
        Source/Assets/Main/FondsVFD68.png
        Source/Assets/Main/Platines4.png
        Source/Assets/Main/CadresGrandsVFD.png
        Source/Assets/Main/FondsMiniVFD64.png
        Source/Assets/Main/CadresMiniVFD64.png
)
target_link_libraries(adLEuclideanDevice PRIVATE adLFacadeAssets)

target_include_directories(adLEuclideanDevice PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

target_sources(adLEuclideanDevice PRIVATE
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
    Source/EuclideanCore.h
)

target_compile_definitions(adLEuclideanDevice PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(adLEuclideanDevice PRIVATE
    juce::juce_audio_utils
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
)
juce_generate_juce_header(adLEuclideanDevice)

if(ADL_BUILD_CLAP)
    if(NOT EXISTS "${CLAP_JUCE_EXTENSIONS_PATH}/CMakeLists.txt")
        message(FATAL_ERROR "Set CLAP_JUCE_EXTENSIONS_PATH to a recursive checkout of clap-juce-extensions")
    endif()
    add_subdirectory("${CLAP_JUCE_EXTENSIONS_PATH}" "${CMAKE_CURRENT_BINARY_DIR}/clap-juce-extensions")
    clap_juce_extensions_plugin(TARGET adLEuclideanDevice
        CLAP_ID "com.adlaudiolab.adleuclideandevice"
        CLAP_FEATURES note-effect)
endif()

# LV2 transport: generate a local JUCE wrapper with PPQ support.
if(TARGET adLEuclideanDevice_LV2)
    set(_adl_original
        "${JUCE_PATH}/modules/juce_audio_plugin_client/juce_audio_plugin_client_LV2.cpp")

    if(NOT EXISTS "${_adl_original}")
        message(FATAL_ERROR "LV2 requires the JUCE source tree")
    endif()

    set_property(DIRECTORY APPEND PROPERTY
        CMAKE_CONFIGURE_DEPENDS "${_adl_original}")

    file(READ "${_adl_original}" _adl_code)

    set(_adl_old1 [=[
barBeat = parser.parseNumericAtom<float> (atomBarBeat);
]=])

    set(_adl_new1 [=[
barBeat = parser.parseNumericAtom<float> (atomBarBeat);

        if (const auto beat = parser.parseNumericAtom<double> (atomBeat))
        {
            if (denominator.has_value() && *denominator > 0)
                info->setPpqPosition (*beat * 4.0 / (double) *denominator);
        }
]=])

    set(_adl_old2 [=[
const auto beatDelta = bps * timeDeltaS;
]=])

    set(_adl_new2 [=[
const auto beatDelta = bps * timeDeltaS;

            if (info->getIsPlaying() && sig->denominator > 0)
            {
                if (const auto ppq = info->getPpqPosition())
                    info->setPpqPosition (*ppq + beatDelta * 4.0 / (double) sig->denominator);
            }
]=])

    string(FIND "${_adl_code}" "${_adl_old1}" _adl_pos1)
    string(FIND "${_adl_code}" "${_adl_old2}" _adl_pos2)
    string(FIND "${_adl_code}" "info->setPpqPosition" _adl_existing)

    if(_adl_pos1 EQUAL -1 OR _adl_pos2 EQUAL -1
       OR NOT _adl_existing EQUAL -1)
        message(FATAL_ERROR "Unexpected JUCE LV2 source")
    endif()

    string(REPLACE "${_adl_old1}" "${_adl_new1}"
        _adl_code "${_adl_code}")
    string(REPLACE "${_adl_old2}" "${_adl_new2}"
        _adl_code "${_adl_code}")

    set(_adl_generated
        "${CMAKE_CURRENT_BINARY_DIR}/generated/adL_JUCE_LV2.cpp")

    file(GENERATE OUTPUT "${_adl_generated}"
        CONTENT "${_adl_code}")

    set_source_files_properties("${_adl_original}"
        PROPERTIES HEADER_FILE_ONLY TRUE)

    target_sources(adLEuclideanDevice_LV2
        PRIVATE "${_adl_generated}")

    target_include_directories(adLEuclideanDevice_LV2 PRIVATE
        "${JUCE_PATH}/modules/juce_audio_plugin_client")

    message(STATUS "adLEuclideanDevice: LV2 PPQ fix enabled")
endif()
