cmake_minimum_required(VERSION 3.16)
project(ctv11 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -pedantic)
endif()

add_library(device STATIC src/device.c)
target_include_directories(device PUBLIC src)

add_library(net STATIC src/net.c)
target_include_directories(net PUBLIC src)
if(WIN32)
  target_link_libraries(net PUBLIC ws2_32)
endif()

add_executable(ctv11 src/main.c)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME help COMMAND ctv11 -h)
  set_tests_properties(help PROPERTIES PASS_REGULAR_EXPRESSION "usage: ctv11")

  add_executable(test_device tests/test_device.c)
  target_link_libraries(test_device PRIVATE device)
  add_test(NAME device COMMAND test_device)

  add_executable(test_net tests/test_net.c)
  target_link_libraries(test_net PRIVATE net)
  add_test(NAME net COMMAND test_net)
  set_tests_properties(net PROPERTIES TIMEOUT 30)
endif()
