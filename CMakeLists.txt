cmake_minimum_required(VERSION 3.16)
project(js_runtime CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(jsruntime
    src/main.cpp
    src/value.cpp
    src/lexer.cpp
    src/parser.cpp
    src/interpreter.cpp
)

target_include_directories(jsruntime PRIVATE include)

enable_testing()
add_test(NAME tc1 COMMAND jsruntime ${CMAKE_SOURCE_DIR}/tests/tc1.js)
add_test(NAME tc2 COMMAND jsruntime ${CMAKE_SOURCE_DIR}/tests/tc2.js)
add_test(NAME tc3 COMMAND jsruntime ${CMAKE_SOURCE_DIR}/tests/tc3.js)
add_test(NAME tc4 COMMAND jsruntime ${CMAKE_SOURCE_DIR}/tests/tc4.js)
add_test(NAME tc5 COMMAND jsruntime ${CMAKE_SOURCE_DIR}/tests/tc5.js)

file(GLOB EDGE_TESTS ${CMAKE_SOURCE_DIR}/tests/edge/*.js)
foreach(EDGE ${EDGE_TESTS})
    get_filename_component(EDGE_NAME ${EDGE} NAME_WE)
    add_test(NAME ${EDGE_NAME} COMMAND jsruntime ${EDGE})
endforeach()
