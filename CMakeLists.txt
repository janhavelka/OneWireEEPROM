cmake_minimum_required(VERSION 3.16)

set(onewireeeprom_sources src/Crc.cpp src/RomId.cpp)

if(COMMAND idf_component_register)
    idf_component_register(SRCS ${onewireeeprom_sources} INCLUDE_DIRS include)
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
else()
    project(OneWireEEPROM LANGUAGES CXX)
    add_library(OneWireEEPROM STATIC ${onewireeeprom_sources})
    add_library(OneWireEEPROM::OneWireEEPROM ALIAS OneWireEEPROM)
    target_include_directories(OneWireEEPROM PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
    target_compile_features(OneWireEEPROM PUBLIC cxx_std_17)

    option(ONEWIRE_EEPROM_BUILD_TESTS "Build portable foundation tests" OFF)
    option(ONEWIRE_EEPROM_BUILD_EXAMPLES "Build host examples" OFF)

    if(ONEWIRE_EEPROM_BUILD_TESTS)
        enable_testing()
        add_executable(onewireeeprom_tests tests/test_crc_rom.cpp)
        target_link_libraries(onewireeeprom_tests PRIVATE OneWireEEPROM)
        add_test(NAME crc_and_rom COMMAND onewireeeprom_tests)
    endif()
    if(ONEWIRE_EEPROM_BUILD_EXAMPLES)
        add_executable(rom_crc_example examples/host/rom_crc.cpp)
        target_link_libraries(rom_crc_example PRIVATE OneWireEEPROM)
    endif()
endif()
