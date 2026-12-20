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

find_package(PNG 1.6 REQUIRED)
find_package(SDL2 REQUIRED CONFIG)

add_library(device STATIC src/device.c)
target_include_directories(device PUBLIC src)

add_library(picture STATIC src/picture.c)
target_link_libraries(picture PUBLIC device PRIVATE PNG::PNG)

add_library(net STATIC src/net.c)
target_include_directories(net PUBLIC src)
if(WIN32)
  target_link_libraries(net PUBLIC ws2_32)
endif()

add_library(log STATIC src/log.c)
target_link_libraries(log PUBLIC device)

add_library(ten11 STATIC src/ten11.c)
target_link_libraries(ten11 PUBLIC device net PRIVATE log)

add_library(window STATIC src/window.c)
target_link_libraries(window PUBLIC picture PRIVATE SDL2::SDL2)

add_executable(ctv11 src/main.c)
target_link_libraries(ctv11 PRIVATE picture ten11 window)

include(CTest)
if(BUILD_TESTING)
  add_test(NAME help COMMAND ctv11 -h)
  set_tests_properties(help PROPERTIES PASS_REGULAR_EXPRESSION "usage: ctv11")

  add_executable(test_device tests/test_device.c)
  target_link_libraries(test_device PRIVATE device)
  add_test(NAME device COMMAND test_device)

  add_executable(test_log tests/test_log.c)
  target_link_libraries(test_log PRIVATE log)
  add_test(NAME log COMMAND test_log)

  add_executable(test_picture tests/test_picture.c)
  target_link_libraries(test_picture PRIVATE picture PNG::PNG)
  add_test(NAME picture COMMAND test_picture)

  add_executable(test_net tests/test_net.c)
  target_link_libraries(test_net PRIVATE net)
  add_test(NAME net COMMAND test_net)
  set_tests_properties(net PROPERTIES TIMEOUT 30)

  add_executable(test_ten11 tests/test_ten11.c)
  target_link_libraries(test_ten11 PRIVATE ten11)
  add_test(NAME ten11 COMMAND test_ten11)
  set_tests_properties(ten11 PROPERTIES TIMEOUT 30)
endif()
