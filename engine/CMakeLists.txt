cmake_minimum_required(VERSION 3.16)

project(DataBridge
    VERSION 1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(JANSSON REQUIRED IMPORTED_TARGET jansson)
pkg_check_modules(LIBXML2 REQUIRED IMPORTED_TARGET libxml-2.0)
pkg_check_modules(LIBCURL REQUIRED IMPORTED_TARGET libcurl)

add_library(databridge_core STATIC
    src/filehandler.c
    src/validator.c
    src/json_parser.c
    src/xml_parser.c
    src/converter.c
)

target_include_directories(databridge_core PUBLIC
    include
)

target_link_libraries(databridge_core PUBLIC
    PkgConfig::JANSSON
    PkgConfig::LIBXML2
    m
)

target_compile_options(databridge_core PRIVATE -Wall -Wextra -pedantic)

add_executable(databridge
    src/main.c
    src/exchange.c
)

target_link_libraries(databridge PRIVATE
    databridge_core
    PkgConfig::LIBCURL
)

target_compile_options(databridge PRIVATE -Wall -Wextra -pedantic)

enable_testing()

add_executable(test_json tests/test_json.c)
target_link_libraries(test_json PRIVATE databridge_core)
target_compile_options(test_json PRIVATE -Wall -Wextra -pedantic)
add_test(NAME test_json COMMAND test_json)

add_executable(test_xml tests/test_xml.c)
target_link_libraries(test_xml PRIVATE databridge_core)
target_compile_options(test_xml PRIVATE -Wall -Wextra -pedantic)
add_test(NAME test_xml COMMAND test_xml)

add_executable(test_converter tests/test_converter.c)
target_link_libraries(test_converter PRIVATE databridge_core)
target_compile_options(test_converter PRIVATE -Wall -Wextra -pedantic)
add_test(NAME test_converter COMMAND test_converter)
