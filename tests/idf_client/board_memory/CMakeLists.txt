get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../../OneWireEEPROM" ABSOLUTE)
include("${root}/cmake/OneWireEEPROMSources.cmake")
include("${root}/backends/esp32/idf/Sources.cmake")
idf_component_register(SRCS ${onewireeeprom_sources} ${onewire_idf_sources}
    INCLUDE_DIRS "${root}/include" "${root}/backends/esp32/idf/include"
    PRIV_REQUIRES esp_driver_gpio esp_pm esp_hw_support freertos)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_compile_definitions(${COMPONENT_LIB} PUBLIC ${onewireeeprom_definitions} ONEWIRE_EEPROM_OVERDRIVE=0)
