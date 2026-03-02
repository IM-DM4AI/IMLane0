cmake_minimum_required(VERSION 3.5...3.29)

project(IMLane LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD "11" CACHE STRING "C++ standard to enforce")

set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_PREFIX_PATH ${PROJECT_SOURCE_DIR}/../../dist/lib ${CMAKE_PREFIX_PATH})

set(IMLANE_ARROW_PATH "${PROJECT_SOURCE_DIR}/../../third_party/arrow/dist")
set(IMLANE_FMT_PATH "${PROJECT_SOURCE_DIR}/../../third_party/fmt/dist")

find_package(IMLane REQUIRED)

message(STATUS "IMLane Include Path: ${IMLane_INCLUDE_DIRS}" )
message(STATUS "IMLane Libraries: ${IMLane_LIBRARIES}" )

add_executable(dbend_cpp_example dbend_cpp_example.cpp) 

target_include_directories(dbend_cpp_example PRIVATE ${IMLane_INCLUDE_DIRS})
target_link_libraries(dbend_cpp_example ${IMLane_LIBRARIES})

target_include_directories(dbend_cpp_example 
    PRIVATE ${PROJECT_SOURCE_DIR}/../../test/converter)

add_executable(dbend_cpp_example_static dbend_cpp_example.cpp) 

target_include_directories(dbend_cpp_example_static PRIVATE ${IMLane_INCLUDE_DIRS})
target_link_libraries(dbend_cpp_example_static ${IMLane_STATIC_LIBRARIES})

target_include_directories(dbend_cpp_example_static  
    PRIVATE ${PROJECT_SOURCE_DIR}/../../test/converter)

message(STATUS "IMLane C Libraries: ${IMLane_C_LIBRARIES}" )

add_executable(dbend_c_example dbend_c_example.cpp)

target_include_directories(dbend_c_example 
    PRIVATE ${PROJECT_SOURCE_DIR}/../../test/converter)

target_include_directories(dbend_c_example PRIVATE ${IMLane_INCLUDE_DIRS})
target_link_libraries(dbend_c_example ${IMLane_C_LIBRARIES} Arrow::arrow_shared)
