cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(orderbook LANGUAGES CXX)

find_package(Threads REQUIRED)

# ThreadSanitizer is on for every build of this project, GoogleTest included.
# It is not passed on to projects that consume the library.
option(ORDERBOOK_TSAN "Build with ThreadSanitizer" ON)
if(ORDERBOOK_TSAN AND PROJECT_IS_TOP_LEVEL)
    if(MSVC)
        message(WARNING "MSVC has no ThreadSanitizer; building without it.")
    else()
        add_compile_options(-fsanitize=thread)
        add_link_options(-fsanitize=thread)
    endif()
endif()

# Header-only library: consumers link orderbook::orderbook.
add_library(orderbook INTERFACE)
add_library(orderbook::orderbook ALIAS orderbook)
target_include_directories(orderbook INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(orderbook INTERFACE cxx_std_20)
target_link_libraries(orderbook INTERFACE Threads::Threads)

include(CTest)
if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL)
    add_executable(header_check tests/checkInclude.cpp)
    target_link_libraries(header_check PRIVATE orderbook::orderbook)
    set_target_properties(header_check PROPERTIES CXX_EXTENSIONS OFF)
    if(MSVC)    
        target_compile_options(header_check PRIVATE /W4)
    else()
        target_compile_options(header_check PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME header_check COMMAND header_check)

    # GoogleTest is downloaded at configure time (needs git and network access).
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG 063de7e9578f82b369302001269680b4b1553359 # v1.18.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # match the MSVC runtime
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    foreach(test_name orderTests orderbookTests)
        add_executable(${test_name} tests/${test_name}.cpp)
        target_link_libraries(${test_name} PRIVATE orderbook::orderbook GTest::gtest_main)
        set_target_properties(${test_name} PROPERTIES CXX_EXTENSIONS OFF)
        gtest_discover_tests(${test_name})
    endforeach()
endif()
