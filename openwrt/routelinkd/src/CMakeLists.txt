cmake_minimum_required(VERSION 3.13)
project(routelinkd C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
add_compile_options(-Wall -Wextra -Werror -Wno-unused-parameter)

set(RL_VERSION "0.0.0-dev" CACHE STRING "Version reported over ubus")
set(RL_BUILD_EPOCH "0" CACHE STRING "Build time (SOURCE_DATE_EPOCH): the clock is not trusted before it")
add_compile_definitions(RL_VERSION="${RL_VERSION}" RL_BUILD_EPOCH=${RL_BUILD_EPOCH})

option(RL_TESTS "Build host unit tests (core only)" OFF)
option(RL_SANITIZE "AddressSanitizer + UndefinedBehaviorSanitizer" OFF)
if(RL_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

# Per-device speed limits need tc-tiny, kmod-sched-core, kmod-sched-flower and kmod-ifb.
# OFF (the default) builds the no-flower package: tcgen.c and shaper.c are left out entirely
# and shaper_stub.c keeps the daemon's control loop intact without ever calling tc.
option(RL_SPEED_LIMITS "Per-device speed limits through tc/flower" OFF)
if(RL_SPEED_LIMITS)
  add_compile_definitions(RL_SPEED_LIMITS=1)
endif()

file(GLOB CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/core/*.c)
if(NOT RL_SPEED_LIMITS)
  list(REMOVE_ITEM CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/core/tcgen.c)
endif()
add_library(rlcore STATIC ${CORE_SOURCES})
target_include_directories(rlcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(rlcore json-c)

if(RL_TESTS)
  enable_testing()
  file(GLOB TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_*.c)
  if(NOT RL_SPEED_LIMITS)
    list(REMOVE_ITEM TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gen.c)
  endif()
  foreach(src ${TEST_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_executable(${name} ${src})
    target_link_libraries(${name} rlcore)
    add_test(NAME ${name} COMMAND ${name})
  endforeach()
else()
  file(GLOB SYS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/sys/*.c)
  # Exactly one implementation of the shaper is linked, never both.
  list(REMOVE_ITEM SYS_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/sys/shaper.c
    ${CMAKE_CURRENT_SOURCE_DIR}/sys/shaper_stub.c)
  if(RL_SPEED_LIMITS)
    list(APPEND SYS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/sys/shaper.c)
  else()
    list(APPEND SYS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/sys/shaper_stub.c)
  endif()
  add_executable(routelinkd main.c ${SYS_SOURCES})
  target_link_libraries(routelinkd rlcore ubox ubus uci mnl blobmsg_json)
  install(TARGETS routelinkd RUNTIME DESTINATION sbin)
endif()
