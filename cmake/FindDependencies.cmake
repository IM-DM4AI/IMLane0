find_package(Threads REQUIRED)

# add boost related dependancies
set(CMAKE_PREFIX_PATH ${IM_3rd_DIR}/boost/dist ${CMAKE_PREFIX_PATH})
set(BOOST_ROOT ${IM_CONTRIB_DIR}/boost/dist)
# set(Boost_NO_SYSTEM_PATHS ON)
# set(Boost_INCLUDE_DIRS ${BOOST_ROOT}/include/boost)
# set(Boost_LIBRARY_DIRS ${BOOST_ROOT}/lib)
find_package(Boost REQUIRED COMPONENTS program_options system)
if(Boost_FOUND)
message(STATUS "Found Boost.")
message(${Boost_LIBRARIES})
include_directories(${Boost_INCLUDE_DIRS})
link_directories(${Boost_LIBRARY_DIRS})
message("Boost_INCLUDE_DIR: ${Boost_INCLUDE_DIRS}")
message("Boost_LIBRARY_DIR: ${Boost_LIBRARY_DIRS}")
endif()
set(Boost_USE_STATIC_LIBS ON)

set(CMAKE_PREFIX_PATH ${IM_3rd_DIR}/fmt/dist ${CMAKE_PREFIX_PATH})
find_package(fmt)

# add spdlog-1.51.1 dependancy
include_directories(${IM_3rd_DIR}/spdlog/)

# add arrow-16.1.0 dependancy
set(CMAKE_PREFIX_PATH ${IM_3rd_DIR}/arrow/dist ${CMAKE_PREFIX_PATH})
find_package(Arrow REQUIRED)
