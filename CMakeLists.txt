cmake_minimum_required(VERSION 3.5...3.29)

project(IMLane LANGUAGES C CXX ASM)

set(IM_SOURCE_DIR ${PROJECT_SOURCE_DIR})
set(IM_3rd_DIR ${IM_SOURCE_DIR}/third_party)
set(IM_INCLUDE_DIR ${IM_SOURCE_DIR}/include)
set(IM_EXPORT_NAME "IMLaneTargets")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(BUILD_IMLANE_SERVER "Build IMLane server components" ON)
option(BUILD_TESTS "Build IMLane tests" ON)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-DIM_DEBUG)
endif()

include(${IM_SOURCE_DIR}/cmake/FindDependencies.cmake)
include(${IM_SOURCE_DIR}/cmake/Utils.cmake)
add_subdirectory(${IM_3rd_DIR})

include_directories(${IM_SOURCE_DIR}/include)

add_subdirectory(${IM_SOURCE_DIR}/src)


if(BUILD_TESTS AND BUILD_IMLANE_SERVER)
  add_subdirectory(${IM_SOURCE_DIR}/test)
endif()

set(INSTALL_LIB_DIR
    ${CMAKE_INSTALL_LIBDIR}
    CACHE PATH "Installation directory for libraries"    
)
set(INSTALL_INCLUDE_DIR
    ${CMAKE_INSTALL_INCLUDEDIR}
    CACHE PATH "Installation directory for header files" 
)
set(INSTALL_CMAKE_DIR ${INSTALL_LIB_DIR}/cmake
    CACHE PATH "Installation directory for CMake files" 
)

foreach(p LIB INCLUDE CMAKE)
  set(var INSTALL_${p}_DIR)
  if(NOT IS_ABSOLUTE "${${var}}")
    set(${var} "${CMAKE_INSTALL_PREFIX}/${${var}}")
  endif()
endforeach()

set(CMAKE_CONFIG_TEMPLATE "${PROJECT_BINARY_DIR}/IMLaneConfig.cmake.tmp")
install(EXPORT "${IM_EXPORT_NAME}" DESTINATION "${INSTALL_CMAKE_DIR}")
export(EXPORT "${IM_EXPORT_NAME}"
       FILE "${PROJECT_BINARY_DIR}/${IM_EXPORT_NAME}.cmake")

file(RELATIVE_PATH REL_INCLUDE_DIR "${INSTALL_CMAKE_DIR}"
     "${INSTALL_INCLUDE_DIR}")
set(CONF_INCLUDE_DIRS "\${IMLane_CMAKE_DIR}/${REL_INCLUDE_DIR}")

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/IMLaneConfig.cmake.in"
    "${PROJECT_BINARY_DIR}${CMAKE_FILES_DIRECTORY}/IMLaneConfig.cmake"
    INSTALL_DESTINATION "${INSTALL_CMAKE_DIR}/IMLaneConfig.cmake" 
    PATH_VARS
    CONF_INCLUDE_DIRS
)

install(
  FILES "${PROJECT_BINARY_DIR}${CMAKE_FILES_DIRECTORY}/IMLaneConfig.cmake"
  DESTINATION "${INSTALL_CMAKE_DIR}")
