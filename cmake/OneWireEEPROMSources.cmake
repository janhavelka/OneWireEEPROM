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
if(ONEWIRE_EEPROM_PROFILE_DS28E07)
    list(APPEND onewireeeprom_sources src/Ds28e07.cpp)
endif()
list(TRANSFORM onewireeeprom_sources PREPEND "${CMAKE_CURRENT_LIST_DIR}/../")
