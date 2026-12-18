cmake_minimum_required(VERSION 3.16)
project(PackedClient LANGUAGES CXX)

add_subdirectory(OneWireEEPROM)
add_executable(packed_client main.cpp)
target_link_libraries(packed_client PRIVATE OneWireEEPROM::OneWireEEPROM)

enable_testing()
add_test(NAME packed_client COMMAND packed_client)
