# SPDX-License-Identifier: MIT
# Include this file when the caller provides its own component target.
set(onewireeeprom_sources
    src/Bus.cpp
    src/Crc.cpp
    src/Driver.cpp
    src/Memory.cpp
    src/Profile.cpp
    src/RomId.cpp
    src/Search.cpp
    src/Transport.cpp
    src/Types.cpp
    src/Version.cpp)
set(onewireeeprom_selection "standard:1,2,3,4")
set(onewireeeprom_definitions "")

# Each optional part supplies its option suffix, stable ID and implementation.
# Apply onewireeeprom_definitions PUBLIC to the target owning these sources.
macro(_onewireeeprom_profile name id source)
    if(COMMAND idf_component_register)
        # Never cache a menu default across SDK configuration changes.
        if(NOT DEFINED ONEWIRE_EEPROM_PROFILE_${name})
            set(ONEWIRE_EEPROM_PROFILE_${name} OFF)
            if(CONFIG_ONEWIRE_EEPROM_PROFILE_${name})
                set(ONEWIRE_EEPROM_PROFILE_${name} ON)
            endif()
        elseif(CONFIG_ONEWIRE_EEPROM_PROFILE_${name} AND NOT ONEWIRE_EEPROM_PROFILE_${name})
            message(FATAL_ERROR "Conflicting ${name} profile selection")
        endif()
    else()
        option(ONEWIRE_EEPROM_PROFILE_${name} "Include the ${name} profile" OFF)
    endif()
    if(NOT "${ONEWIRE_EEPROM_PROFILE_${name}}" MATCHES "^(ON|OFF|0|1|TRUE|FALSE)$")
        message(FATAL_ERROR "Invalid ${name} profile selection")
    endif()
    if(ONEWIRE_EEPROM_PROFILE_${name})
        if("${ARGV3}" STREQUAL "OVERDRIVE")
            if(NOT "${ONEWIRE_EEPROM_OVERDRIVE}" MATCHES "^(ON|1|TRUE)$")
                message(FATAL_ERROR "${name} requires ONEWIRE_EEPROM_OVERDRIVE=ON")
            endif()
            if(COMMAND idf_component_register OR CMAKE_CROSSCOMPILING OR NOT ONEWIRE_EEPROM_BUILD_TESTS
               OR NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/../tests/overdrive/Transition.cpp")
                message(FATAL_ERROR "${name} overdrive is unavailable outside native checkout tests")
            endif()
            list(APPEND onewireeeprom_definitions ONEWIRE_EEPROM_OVERDRIVE=1)
        endif()
        # Exact variants can share one implementation.
        if(NOT "${source}" IN_LIST onewireeeprom_sources)
            list(APPEND onewireeeprom_sources ${source})
        endif()
        string(APPEND onewireeeprom_selection ",${id}")
        list(APPEND onewireeeprom_definitions ONEWIRE_EEPROM_CONFIG_${name}=1)
        # Mark selected sources independently of the owner's target flags.
        if(NOT CMAKE_SCRIPT_MODE_FILE)
            set_property(SOURCE "${CMAKE_CURRENT_LIST_DIR}/../${source}" APPEND PROPERTY
                         COMPILE_DEFINITIONS ONEWIRE_EEPROM_SELECTED_SOURCE)
        endif()
    else()
        list(APPEND onewireeeprom_definitions ONEWIRE_EEPROM_CONFIG_${name}=0)
    endif()
endmacro()

_onewireeeprom_profile(DS24B33A 6 src/Ds24b33A.cpp)
_onewireeeprom_profile(DS28E07 8 src/Ds28e07.cpp)
_onewireeeprom_profile(DS2433 9 src/Ds2433.cpp)
_onewireeeprom_profile(DS2430A 10 src/Ds2430a.cpp)
_onewireeeprom_profile(DS28EC20 11 src/Ds28ec20.cpp)
_onewireeeprom_profile(DS28EC20A 12 src/Ds28ec20.cpp)
_onewireeeprom_profile(DS28E04 13 src/Ds28e04.cpp)
_onewireeeprom_profile(DS28E05 14 src/Ds28e05.cpp OVERDRIVE)
_onewireeeprom_profile(TMF0008 16 src/Tmf0008.cpp)
_onewireeeprom_profile(TMF0020 17 src/Tmf0020.cpp)
_onewireeeprom_profile(TMF0064 18 src/Tmf0064.cpp)
_onewireeeprom_profile(DS2502 19 src/Ds2502.cpp)
_onewireeeprom_profile(DS2505 20 src/Ds2505.cpp)
_onewireeeprom_profile(DS2506 21 src/Ds2506.cpp)
_onewireeeprom_profile(DS28E54 22 src/Ds28e54.cpp)
_onewireeeprom_profile(DS2432 23 src/Ds2432.cpp)
_onewireeeprom_profile(GX2431 24 src/Gx2431.cpp)
_onewireeeprom_profile(GXE00 25 src/Gxe00.cpp)
_onewireeeprom_profile(GX2505 28 src/Gx2505.cpp)
if(ONEWIRE_EEPROM_PROFILE_TMF0008 OR ONEWIRE_EEPROM_PROFILE_TMF0020 OR ONEWIRE_EEPROM_PROFILE_TMF0064)
    list(APPEND onewireeeprom_sources src/Tmf.cpp)
endif()
list(TRANSFORM onewireeeprom_sources PREPEND "${CMAKE_CURRENT_LIST_DIR}/../")
