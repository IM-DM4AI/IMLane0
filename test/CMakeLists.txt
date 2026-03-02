find_package(Threads REQUIRED)

add_executable(logger_test logger_test.cpp)
target_link_libraries(logger_test 
    imlane_common)

add_executable(serializer_test serializer_test.cpp)
target_link_libraries(serializer_test 
    imlane_common)

add_executable(nanoarrow_test nanoarrow_test.cpp)
target_link_libraries(nanoarrow_test
    Arrow::arrow_shared 
    imlane_nanoarrow_headers 
    imlane_nanoarrow)

add_executable(lane_manager_test lane_manager_test.cpp)
target_link_libraries(lane_manager_test
    imlane_static 
    imlane_coordinator)

add_executable(smoke_test smoke_test.cpp) 
target_link_libraries(smoke_test 
    dbendrt_cxx)
target_include_directories(smoke_test PRIVATE converter)

add_executable(c_smoke_test c_smoke_test.cpp) 
target_link_libraries(c_smoke_test 
    dbendrt_c Arrow::arrow_shared)
target_include_directories(smoke_test PRIVATE converter)

add_executable(benchmark_test benchmark_test.cpp) 
target_link_libraries(benchmark_test 
    dbendrt_cxx)

add_executable(gil_test gil_test.cpp)
target_link_libraries(gil_test 
    Threads::Threads
    pybind11::embed
)