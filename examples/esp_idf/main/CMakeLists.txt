set(common "${CMAKE_CURRENT_LIST_DIR}/../../common")
idf_component_register(SRCS main.cpp "${common}/Job.cpp" "${common}/Console.cpp" "${common}/Protocol.cpp"
    INCLUDE_DIRS "${common}" PRIV_REQUIRES OneWireEEPROM idf esp_timer esp_hal_uart heap esp_system esp_hw_support)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
