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