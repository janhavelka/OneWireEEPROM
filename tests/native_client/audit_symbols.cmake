# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.16)

# Subtract symbols supplied by the other core objects. Allow byte primitives,
# stack protection, compiler instrumentation and the libstdc++ assertion
# runtime used by Debug builds with checked standard-library access.
execute_process(COMMAND "${NM}" -g -P "${ARCHIVE}"
    RESULT_VARIABLE status OUTPUT_VARIABLE output)
if(NOT status EQUAL 0)
    message(FATAL_ERROR "Could not inspect the portable archive")
endif()
string(REPLACE "\n" ";" lines "${output}")
foreach(line IN LISTS lines)
    if(line MATCHES "^([^ ]+) ([A-Za-z?]) ")
        set(name "${CMAKE_MATCH_1}")
        if(CMAKE_MATCH_2 MATCHES "^[Uwv]$")
            list(APPEND undefined "${name}")
        else()
            list(APPEND defined "${name}")
        endif()
    endif()
endforeach()
if(NOT defined)
    message(FATAL_ERROR "Portable archive had no external definitions")
endif()
list(REMOVE_DUPLICATES undefined)
foreach(name IN LISTS undefined)
    if(NOT name IN_LIST defined AND
       NOT name MATCHES "^(memcmp|memcpy|memmove|memset|__stack_chk_(fail|guard)|___chkstk_ms|__asan_.*|__ubsan_.*|_GLOBAL_OFFSET_TABLE_|_ZSt21__glibcxx_assert_failPKciS0_S0_)$")
        message(FATAL_ERROR "Unexpected portable core dependency: ${name}")
    endif()
endforeach()
