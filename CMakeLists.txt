cmake_minimum_required(VERSION 3.16)

project(mdcompiler LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mdcompiler
    src/main.cpp
    src/compiler.cpp
    docs/docs.c
)

target_include_directories(mdcompiler PRIVATE src docs)

add_executable(mdcompiler-client src/r/cli/cli.c)

add_executable(mdcompiler-example-c examples/hello.c)
add_executable(mdcompiler-example-cpp examples/hello.cpp)
add_executable(mdcompiler-program program.c)

install(TARGETS mdcompiler mdcompiler-client RUNTIME DESTINATION bin)

enable_testing()
add_test(
    NAME cli_help
    COMMAND mdcompiler --help
)
add_test(
    NAME cli_docs
    COMMAND mdcompiler docs
)
add_test(
    NAME cli_docs_protocol
    COMMAND mdcompiler docs protocol
)
add_test(
    NAME client_help
    COMMAND mdcompiler-client --help
)
add_test(
    NAME client_build_c
    COMMAND mdcompiler-client
        $<TARGET_FILE:mdcompiler>
        build
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.c"
        "--compiler=${CMAKE_C_COMPILER}"
        "--output=${CMAKE_CURRENT_BINARY_DIR}/client-test-c"
)
add_test(
    NAME client_run_cpp
    COMMAND mdcompiler-client
        $<TARGET_FILE:mdcompiler>
        run
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.cpp"
        "--compiler=${CMAKE_CXX_COMPILER}"
        "--output=${CMAKE_CURRENT_BINARY_DIR}/client-test-cpp"
)
add_test(
    NAME example_c
    COMMAND $<TARGET_FILE:mdcompiler-example-c>
)
add_test(
    NAME example_cpp
    COMMAND $<TARGET_FILE:mdcompiler-example-cpp>
)
add_test(
    NAME program_c
    COMMAND mdcompiler-program CTest
)
