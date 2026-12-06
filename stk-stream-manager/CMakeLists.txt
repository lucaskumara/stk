cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" OFF)
option(ENABLE_QT "Use Qt functionality" OFF)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

if(ENABLE_FRONTEND_API)
  find_package(obs-frontend-api REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
endif()

if(ENABLE_QT)
  find_package(Qt6 COMPONENTS Widgets Core)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
  target_compile_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
  )
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    src/plugin-main.cpp
    src/http.cpp
    src/http.hpp
    src/kick-api.hpp
    src/kick.cpp
    src/kick.hpp
    src/loopback.cpp
    src/loopback.hpp
    src/manager-dock.cpp
    src/manager-dock.hpp
    src/manager-fields.hpp
    src/manager-platforms.hpp
    src/oauth.hpp
    src/secret-store.cpp
    src/secret-store.hpp
    src/settings-store.cpp
    src/settings-store.hpp
    src/twitch-api.hpp
    src/twitch.cpp
    src/twitch.hpp
    src/url-form.hpp
    src/worker.hpp
    src/youtube-api.hpp
    src/youtube.cpp
    src/youtube.hpp
)

# Kick's and YouTube's sign-ins need the apps' client secrets. They are kept out of git (<name>-secret.txt,
# git-ignored) and reach the code through generated headers, so they never show in build logs. Without
# a file the plugin still builds, and that platform says it can't sign in.
function(stk_secret name macro)
  set(_file "${CMAKE_CURRENT_SOURCE_DIR}/${name}-secret.txt")
  set(_secret "")
  if(EXISTS "${_file}")
    file(READ "${_file}" _secret)
    string(STRIP "${_secret}" _secret)
    if(NOT _secret MATCHES "^[A-Za-z0-9._~-]*$")
      message(FATAL_ERROR "${name}-secret.txt should hold only the client secret (letters, digits, . _ ~ -).")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_file}")
  endif()
  file(
    CONFIGURE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/${name}-secret.h"
    CONTENT "#pragma once\n#define ${macro} \"@_secret@\"\n"
    @ONLY
  )
endfunction()
stk_secret(kick KICK_CLIENT_SECRET)
stk_secret(youtube YOUTUBE_CLIENT_SECRET)
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

# The local server Kick's and YouTube's sign-ins hand the browser back to (src/loopback.cpp). OBS ships Qt Network.
find_package(Qt6 REQUIRED COMPONENTS Network)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Network)

# Platform API calls (src/http.cpp). OBS ships libcurl itself.
find_package(CURL REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE CURL::libcurl)

# Encrypts sign-in tokens with DPAPI (src/secret-store.cpp).
if(WIN32)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE crypt32)
endif()

# The dock page. dock-ui/ builds into data/dock/index.html, which ships in the plugin's data folder.
# It builds while configuring so the page is in data/ before the data files are collected, and
# editing dock-ui/ makes the next build configure (and so rebuild the page) again.
set(_dock_ui "${CMAKE_CURRENT_SOURCE_DIR}/dock-ui")
find_program(NPM_EXECUTABLE NAMES npm.cmd npm REQUIRED)
if(NOT EXISTS "${_dock_ui}/node_modules")
  execute_process(COMMAND "${NPM_EXECUTABLE}" ci WORKING_DIRECTORY "${_dock_ui}" COMMAND_ERROR_IS_FATAL ANY)
endif()
execute_process(COMMAND "${NPM_EXECUTABLE}" run build WORKING_DIRECTORY "${_dock_ui}" COMMAND_ERROR_IS_FATAL ANY)
file(GLOB_RECURSE _dock_ui_sources "${_dock_ui}/src/*")
set_property(
  DIRECTORY
  APPEND
  PROPERTY
    CMAKE_CONFIGURE_DEPENDS
      ${_dock_ui_sources}
      "${_dock_ui}/index.html"
      "${_dock_ui}/package-lock.json"
      "${_dock_ui}/vite.config.ts"
)

if(MSVC)
  # Control Flow Guard and extra runtime checks. /guard:cf can't be combined with Debug's /ZI.
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/guard:cf> /sdl)
  target_link_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<NOT:$<CONFIG:Debug>>:/GUARD:CF> /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA
  )
endif()

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})

# Checks for the plugin's pure logic, in a program of their own that needs no OBS. Built with the
# plugin; run them with `ctest --test-dir build_x64 -C RelWithDebInfo`.
if(ENABLE_QT)
  enable_testing()
  add_executable(${CMAKE_PROJECT_NAME}-tests tests/plugin-tests.cpp)
  target_link_libraries(${CMAKE_PROJECT_NAME}-tests PRIVATE Qt6::Core)
  if(WIN32)
    # Puts Qt's DLLs next to the program so it starts without Qt on the PATH.
    add_custom_command(
      TARGET ${CMAKE_PROJECT_NAME}-tests
      POST_BUILD
      COMMAND
        "${CMAKE_COMMAND}" -E copy_if_different $<TARGET_RUNTIME_DLLS:${CMAKE_PROJECT_NAME}-tests>
        $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}-tests>
      COMMAND_EXPAND_LISTS
    )
  endif()
  add_test(NAME plugin-tests COMMAND ${CMAKE_PROJECT_NAME}-tests)
endif()
