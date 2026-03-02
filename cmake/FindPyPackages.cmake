execute_process(
  COMMAND "python" -c "import pyarrow; print(pyarrow.get_include())"
  OUTPUT_VARIABLE PYARROW_INCLUDE_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

execute_process(
  COMMAND "python" -c "import pyarrow; print(pyarrow.get_library_dirs()[0])"
  OUTPUT_VARIABLE PYARROW_LIB_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

message(STATUS "PYARROW_INCLUDE_DIR: ${PYARROW_INCLUDE_DIR}")
message(STATUS "PYARROW_LIB_DIR: ${PYARROW_LIB_DIR}")

message(STATUS "Building with Ray backend support, finding ray core package")
execute_process(
  COMMAND "python" -c "import ray; print(ray.__path__[0])"
  OUTPUT_VARIABLE RAY_CORE_PACKAGE_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
message(STATUS "RAY_CORE_PACKAGE_DIR: ${RAY_CORE_PACKAGE_DIR}")
if(NOT RAY_CORE_PACKAGE_DIR)
    message(FATAL_ERROR "Ray core package not found.")
endif()
