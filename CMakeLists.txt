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
  find_package(Qt6 COMPONENTS Widgets Core Svg)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets Qt6::Svg)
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
    src/multistream-dock.cpp
    src/multistream-dock.hpp
    src/destination-settings-dialog.cpp
    src/destination-settings-dialog.hpp
    src/destination-config.hpp
    src/extra-streams.cpp
    src/extra-streams.hpp
    src/main-service.cpp
    src/main-service.hpp
    src/secret-store.cpp
    src/secret-store.hpp
    src/settings-store.cpp
    src/settings-store.hpp
)

if(WIN32)
  # DPAPI, used to encrypt stream keys at rest.
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE crypt32)
endif()

if(MSVC)
  # Control Flow Guard and extra runtime checks. /guard:cf can't be combined with Debug's /ZI.
  target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/guard:cf> /sdl)
  target_link_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<NOT:$<CONFIG:Debug>>:/GUARD:CF> /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA
  )
endif()

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})
