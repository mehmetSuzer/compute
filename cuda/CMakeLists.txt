
find_package(CUDAToolkit REQUIRED)

add_executable(cuda
    main.cpp
    solver.hpp
    solver.cu
    particle_pool.hpp
    particle_pool.cpp
    kernel.hpp
    cuda_math.cuh
)

target_link_libraries(cuda
    PRIVATE 
        compute_compiler_flags
        CUDA::cudart
)

