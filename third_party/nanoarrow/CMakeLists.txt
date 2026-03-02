set(NANOARROW_SRCS
    flatcc.c
    nanoarrow_device.c
    nanoarrow_ipc.c
    nanoarrow_testing.cc
    nanoarrow.c
)

add_library(imlane_nanoarrow ${NANOARROW_SRCS})

target_include_directories(imlane_nanoarrow PRIVATE "include/nanoarrow")
