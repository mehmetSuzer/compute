
#include "solver.hpp"

template<class Kernel>
__global__ void UpdateDensitiesKernel(float3* positions, float* densities, size_t size, float particleMass) 
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= size) 
    {
        return;
    }

    float density = particleMass * Kernel::ZERO_DISTANCE_W;

    for (size_t j = 0ul; j < size; ++j)
    {
        if (i == j)
        {
            continue;
        }

        float3 diff = positions[i] - positions[j];
        float dist2 = dot(diff, diff);
        if (dist2 >= Kernel::RADIUS * Kernel::RADIUS) 
        {
            continue;
        }

        float dist = sqrtf(dist2);
        density += particleMass * Kernel::W(dist);
    }
    densities[i] = density;
}

__global__ void UpdatePressuresKernel(float* densities, float* pressures, size_t size, float restDensity, float pressureStiffness, float pressureGamma) 
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= size)
    {
        return;
    }

    float ratio = densities[i] / restDensity;
    pressures[i] = pressureStiffness * (powf(ratio, pressureGamma) - 1.0f);
}

template<class Kernel>
__global__ void UpdateForcesKernel(float3* positions, float* densities, float* pressures, float3* forces, size_t size, float particleMass) 
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= size)
    {
        return;
    }

    float3 force = make_float3(0.0f, 0.0f, 0.0f);

    for (size_t j = 0ul; j < size; ++j)
    {
        if (i == j)
        {
            continue;
        }

        float3 diff = positions[i] - positions[j];
        float dist2 = dot(diff, diff);
        if (dist2 < 1e-5f || dist2 >= Kernel::RADIUS * Kernel::RADIUS)
        {
            continue;
        }

        float dist = sqrtf(dist2);
        float3 direction = diff / dist;
        float3 gradient = direction * Kernel::WDrv(dist);

        float pressureInfluence1 = pressures[i] / (densities[i] * densities[i]);
        float pressureInfluence2 = pressures[j] / (densities[j] * densities[j]);

        force = force - (gradient * (particleMass * (pressureInfluence1 + pressureInfluence2)));
    }
    forces[i] = force;
}

__global__ void IntegrateKernel(float3* positions, float3* velocities, float3* forces, size_t size, float3 gravity, float stepTime, float particleMass) 
{
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= size)
    {
        return;
    }

    float3 acceleration = gravity + (forces[i] / particleMass);
    velocities[i] = velocities[i] + (acceleration * stepTime);
    positions[i] = positions[i] + (velocities[i] * stepTime);
}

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
    float stepTime) 
{
    int threads = 256;
    int blocks = (size + threads - 1) / threads;

    UpdateDensitiesKernel<Kernel><<<blocks, threads>>>(d_positions, d_densities, size, particleMass);
    
    UpdatePressuresKernel<<<blocks, threads>>>(d_densities, d_pressures, size, restDensity, pressureStiffness, pressureGamma);
    
    UpdateForcesKernel<Kernel><<<blocks, threads>>>(d_positions, d_densities, d_pressures, d_forces, size, particleMass);
    
    IntegrateKernel<<<blocks, threads>>>(d_positions, d_velocities, d_forces, size, gravity, stepTime, particleMass);
    
    cudaDeviceSynchronize();
}

template void LaunchCudaSolverPipeline<Poly6Kernel>(float3*, float3*, float3*, float*, float*, size_t, float, float, float, float, float3, float);

