cmake_minimum_required(VERSION 3.12)
project(SCPPMS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

# Shared core library (all src/*.cpp except main.cpp) so tests can link cleanly
set(CORE_SOURCES ${APP_SOURCES})
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(scppms_core ${CORE_SOURCES})
target_include_directories(scppms_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(MSVC)
    target_compile_options(scppms_core PUBLIC /W4)
else()
    target_compile_options(scppms_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(scppms "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
target_link_libraries(scppms PRIVATE scppms_core)

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
)

if(TEST_SOURCES)
    enable_testing()
    add_executable(scppms_tests ${TEST_SOURCES})
    target_include_directories(scppms_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests"
    )
    target_link_libraries(scppms_tests PRIVATE scppms_core)
    add_test(NAME SCPPMS_AcceptanceTests COMMAND scppms_tests)
endif()