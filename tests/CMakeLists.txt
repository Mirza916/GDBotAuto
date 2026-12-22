# Oyunsuz cekirdek testi (GD veya Geode gerekmez):
#   cmake -S tests -B build-tests && cmake --build build-tests && build-tests/core_test
cmake_minimum_required(VERSION 3.25)
project(mz-core-tests CXX C)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)

include(FetchContent)
FetchContent_Declare(result GIT_REPOSITORY https://github.com/geode-sdk/result.git GIT_TAG 1668d22)
FetchContent_Declare(json GIT_REPOSITORY https://github.com/geode-sdk/json.git GIT_TAG v4.1.0)
FetchContent_MakeAvailable(result json)

add_executable(core_test core_test.cpp ../src/core/MacroJson.cpp)
target_link_libraries(core_test PRIVATE mat-json)
target_compile_options(core_test PRIVATE -O1 -Wall -Wextra -Wno-unused-parameter)

option(MZ_SANITIZE "AddressSanitizer + UBSan" OFF)
if (MZ_SANITIZE)
    target_compile_options(core_test PRIVATE -fsanitize=address,undefined)
    target_link_options(core_test PRIVATE -fsanitize=address,undefined)
endif()
