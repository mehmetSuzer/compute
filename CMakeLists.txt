
cmake_minimum_required (VERSION 3.28)

project (compute
    VERSION 0.1.0
    LANGUAGES C CXX CUDA
    DESCRIPTION "Compute Shader Applications"
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CUDA_STANDARD 20)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_library(compute_compiler_flags INTERFACE)

target_compile_options(compute_compiler_flags
    INTERFACE
        $<$<CONFIG:Release>:-flto>    
        -Wall
        -Wextra
        -Wshadow
)

target_link_options(compute_compiler_flags
    INTERFACE 
        $<$<CONFIG:Release>:-flto>
)

add_subdirectory(opengl)
add_subdirectory(vulkan)
add_subdirectory(cuda)

