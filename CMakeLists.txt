cmake_minimum_required(VERSION 3.14)
project(sicxe_two_pass_assembler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(sicxe_core src/optable.cpp src/assembler.cpp)
target_include_directories(sicxe_core PUBLIC include)

add_executable(sicxe_asm src/main.cpp)
target_link_libraries(sicxe_asm PRIVATE sicxe_core)

enable_testing()
add_executable(test_assembler tests/test_assembler.cpp)
target_link_libraries(test_assembler PRIVATE sicxe_core)
add_test(NAME AssemblerTests COMMAND test_assembler)
