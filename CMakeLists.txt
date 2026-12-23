cmake_minimum_required(VERSION 3.19)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" VER_RAW)
string(STRIP ${VER_RAW} HYPRWB_VERSION)

add_compile_definitions(HYPRWB_VERSION="${HYPRWB_VERSION}")

project(
  hyprwb
  VERSION ${HYPRWB_VERSION}
  DESCRIPTION "A wellbeing app for Wayland compositors")

include(CTest)
include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(
  deps
  REQUIRED
  IMPORTED_TARGET
  hyprtoolkit>=0.8.0
  hyprutils>=0.14.5
  hyprwire
  libdrm
  pixman-1
  xkbcommon)

set(CMAKE_CXX_STANDARD 23)
add_compile_options(
  -Wall
  -Wextra
  -Wno-unused-parameter
  -Wno-unused-value
  -Wno-missing-field-initializers
  -Wpedantic)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

if(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES DEBUG)
  message(STATUS "Configuring hyprwb in Debug")
  add_compile_definitions(HYPRWB_DEBUG)
  set(BUILD_TESTING ON)
else()
  add_compile_options(-O3)
  message(STATUS "Configuring hyprwb in Release")
  set(BUILD_TESTING OFF)
endif()

file(GLOB_RECURSE COMMONFILES CONFIGURE_DEPENDS "src/common/*.cpp")
file(GLOB_RECURSE DAEMONFILES CONFIGURE_DEPENDS "src/daemon/*.cpp")
file(GLOB_RECURSE GUIFILES CONFIGURE_DEPENDS "src/gui/*.cpp")

# Hyprwire protocols, the daemon serves them and the gui is a client
set(PROTOCOLS_DIR ${CMAKE_BINARY_DIR}/protocols)
file(MAKE_DIRECTORY ${PROTOCOLS_DIR})

function(hyprwireProtocol protoName side)
  set(xml ${CMAKE_SOURCE_DIR}/protocols/${protoName}.xml)

  if(side STREQUAL "client")
    set(flags --client)
  endif()

  add_custom_command(
    OUTPUT ${PROTOCOLS_DIR}/${protoName}-${side}.cpp
           ${PROTOCOLS_DIR}/${protoName}-${side}.hpp
    COMMAND hyprwire-scanner ${flags} ${xml} ${PROTOCOLS_DIR}/
    DEPENDS ${xml})
endfunction()

hyprwireProtocol(hyprwb_core server)
hyprwireProtocol(hyprwb_core client)

list(APPEND DAEMONFILES ${PROTOCOLS_DIR}/hyprwb_core-server.cpp)
list(APPEND GUIFILES ${PROTOCOLS_DIR}/hyprwb_core-client.cpp)

add_executable(hyprwbd ${DAEMONFILES} ${COMMONFILES})
add_executable(hyprwb ${GUIFILES} ${COMMONFILES})

target_include_directories(hyprwbd PRIVATE ${PROTOCOLS_DIR})
target_include_directories(hyprwb PRIVATE ${PROTOCOLS_DIR})

target_link_libraries(hyprwbd PkgConfig::deps)
target_link_libraries(hyprwb PkgConfig::deps)

# Tests
if(BUILD_TESTING)
  enable_testing()

  find_package(GTest CONFIG REQUIRED)
  include(GoogleTest)

  file(GLOB_RECURSE TESTFILES CONFIGURE_DEPENDS "tests/*.cpp")
  set(TESTEDFILES ${COMMONFILES} ${DAEMONFILES} ${GUIFILES})
  list(FILTER TESTEDFILES EXCLUDE REGEX "src/(daemon|gui)/main.cpp$")

  if(TESTFILES)
    add_executable(hyprwb_tests ${TESTFILES} ${TESTEDFILES})
    target_include_directories(hyprwb_tests PRIVATE "./src" ${PROTOCOLS_DIR})
    target_link_libraries(hyprwb_tests PRIVATE GTest::gtest_main PkgConfig::deps)

    gtest_discover_tests(hyprwb_tests)
  endif()
endif()

install(
  FILES contrib/hyprwb.desktop
  DESTINATION "share/applications")

option(SYSTEMD_SERVICES "Install the systemd user service, started with every graphical session" ON)

if(SYSTEMD_SERVICES)
  set(SYSTEMD_USER_DIR "lib/systemd/user")

  configure_file(contrib/hyprwbd.service.in hyprwbd.service @ONLY)

  install(
    FILES ${CMAKE_BINARY_DIR}/hyprwbd.service
    DESTINATION ${SYSTEMD_USER_DIR})

  # enabled out of the box, as if it was enabled with systemctl. Masking it turns it off
  install(
    CODE "
    set(WANTS \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${SYSTEMD_USER_DIR}/graphical-session.target.wants\")
    file(MAKE_DIRECTORY \"\${WANTS}\")
    file(CREATE_LINK ../hyprwbd.service \"\${WANTS}/hyprwbd.service\" SYMBOLIC)
    message(STATUS \"Installing: \${WANTS}/hyprwbd.service\")")
endif()

install(TARGETS hyprwbd hyprwb)
