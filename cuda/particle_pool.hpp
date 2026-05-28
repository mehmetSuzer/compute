
#pragma once

#include <vector>
#include <cuda_runtime.h>
#include <device_launch_parameters.h>

struct ParticlePool final
{
public:
    static constexpr float PARTICLE_RADIUS = 0.1f;
    static constexpr float PARTICLE_MASS   = 1.0f;

    std::vector<float3> positions;
    std::vector<float3> velocities;
    std::vector<float3> forces;
    std::vector<float>  densities;
    std::vector<float>  pressures;

    size_t size = 0ul;

    float3* d_positions  = nullptr;
    float3* d_velocities = nullptr;
    float3* d_forces     = nullptr;
    float*  d_densities  = nullptr;
    float*  d_pressures  = nullptr;

    ParticlePool(size_t n) noexcept;
    ~ParticlePool() noexcept;
    
    void CopyToGPU() const noexcept;
    void CopyToCPU() noexcept;
    void PrintState() noexcept;
};

