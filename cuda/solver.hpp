
#pragma once

#include <cuda_runtime.h>
#include "cuda_math.cuh"
#include "kernel.hpp"
#include "particle_pool.hpp"

template<class Kernel>
void LaunchCudaSolverPipeline(
    float3* d_positions, 
    float3* d_velocities, 
    float3* d_forces, 
    float* d_densities, 
    float* d_pressures,
    size_t size, 
    float particleMass, 
    float restDensity, 
    float pressureStiffness, 
    float pressureGamma, 
    float3 gravity, 
    float stepTime);

template<class Kernel>
class Solver final
{
private:
    float m_restDensity;
    float m_pressureStiffness;
    float m_pressureGamma;

public:
    Solver(float restDensity = 12.3f, float pressureStiffness = 14.3f, float pressureGamma = 3.0f) : 
        m_restDensity(restDensity), 
        m_pressureStiffness(pressureStiffness), 
        m_pressureGamma(pressureGamma) { }

    void Step(ParticlePool& pool, float stepTime) noexcept
    {
        float3 gravity = make_float3(0.0f, 0.0f, -1.0f);
        
        LaunchCudaSolverPipeline<Kernel>(
            pool.d_positions, 
            pool.d_velocities, 
            pool.d_forces, 
            pool.d_densities, 
            pool.d_pressures,
            pool.size,
            ParticlePool::PARTICLE_MASS,
            m_restDensity,
            m_pressureStiffness,
            m_pressureGamma,
            gravity,
            stepTime
        );
    }
};

