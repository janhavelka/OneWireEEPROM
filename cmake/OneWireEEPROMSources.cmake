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
list(TRANSFORM onewireeeprom_sources PREPEND "${CMAKE_CURRENT_LIST_DIR}/../")
