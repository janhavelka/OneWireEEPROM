include(${CMAKE_CURRENT_LIST_DIR}/Sources.cmake)
idf_component_register(SRCS ${onewire_idf_sources} INCLUDE_DIRS include
    REQUIRES OneWireEEPROM PRIV_REQUIRES esp_driver_gpio esp_pm esp_hw_support freertos)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
