cmake_minimum_required(VERSION 3.16)
project(sis VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(SIS_BUILD_TESTS "Build unit and integration tests" ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# Core library: everything except main(), so tests can link it too.
add_library(sis_core
  src/validator.cpp
  src/logger.cpp
  src/repository.cpp
  src/cli.cpp
  src/config.cpp
)
target_include_directories(sis_core PUBLIC include)
target_link_libraries(sis_core PUBLIC PkgConfig::PQXX)
target_compile_options(sis_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)
install(TARGETS sis RUNTIME DESTINATION bin)

if(SIS_BUILD_TESTS)
  enable_testing()
  find_package(GTest REQUIRED)
  add_executable(sis_tests
    tests/test_validator.cpp
    tests/test_cli_args.cpp
    tests/test_repository.cpp
  )
  target_link_libraries(sis_tests PRIVATE sis_core GTest::gtest_main)
  add_test(NAME sis_tests COMMAND sis_tests)
endif()
