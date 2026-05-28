
#include <iostream>
#include "particle_pool.hpp"

ParticlePool::ParticlePool(size_t n) noexcept
{
    size = n;
    positions.resize(size);
    velocities.resize(size);
    forces.resize(size);
    densities.resize(size);
    pressures.resize(size);

    cudaMalloc(&d_positions,  size * sizeof(float3));
    cudaMalloc(&d_velocities, size * sizeof(float3));
    cudaMalloc(&d_forces,     size * sizeof(float3));
    cudaMalloc(&d_densities,  size * sizeof(float));
    cudaMalloc(&d_pressures,  size * sizeof(float));

    cudaMemset(d_positions,  0, size * sizeof(float3));
    cudaMemset(d_velocities, 0, size * sizeof(float3));
    cudaMemset(d_forces,     0, size * sizeof(float3));
    cudaMemset(d_densities,  0, size * sizeof(float3));
    cudaMemset(d_pressures,  0, size * sizeof(float3));
}

ParticlePool::~ParticlePool() noexcept
{
    if (d_positions)  { cudaFree(d_positions);  d_positions  = nullptr; }
    if (d_velocities) { cudaFree(d_velocities); d_velocities = nullptr; }
    if (d_forces)     { cudaFree(d_forces);     d_forces     = nullptr; }
    if (d_densities)  { cudaFree(d_densities);  d_densities  = nullptr; }
    if (d_pressures)  { cudaFree(d_pressures);  d_pressures  = nullptr; }
}

void ParticlePool::CopyToGPU() const noexcept
{
    cudaMemcpy(d_positions,  positions.data(),  size * sizeof(float3), cudaMemcpyHostToDevice);
    cudaMemcpy(d_velocities, velocities.data(), size * sizeof(float3), cudaMemcpyHostToDevice);
    cudaMemcpy(d_forces,     forces.data(),     size * sizeof(float3), cudaMemcpyHostToDevice);
    cudaMemcpy(d_densities,  densities.data(),  size * sizeof(float),  cudaMemcpyHostToDevice);
    cudaMemcpy(d_pressures,  pressures.data(),  size * sizeof(float),  cudaMemcpyHostToDevice);
}

void ParticlePool::CopyToCPU() noexcept
{
    cudaMemcpy(positions.data(),  d_positions,  size * sizeof(float3), cudaMemcpyDeviceToHost);
    cudaMemcpy(velocities.data(), d_velocities, size * sizeof(float3), cudaMemcpyDeviceToHost);
    cudaMemcpy(forces.data(),     d_forces,     size * sizeof(float3), cudaMemcpyDeviceToHost);
    cudaMemcpy(densities.data(),  d_densities,  size * sizeof(float),  cudaMemcpyDeviceToHost);
    cudaMemcpy(pressures.data(),  d_pressures,  size * sizeof(float),  cudaMemcpyDeviceToHost);
}

void ParticlePool::PrintState() noexcept
{
    for (size_t i = 0ul; i < size; ++i)
    {
        std::cout << "Particle " << i << ": pos = (" << positions[i].x  << ", " << positions[i].y  << ", " << positions[i].z
                                      << ") vel = (" << velocities[i].x << ", " << velocities[i].y << ", " << velocities[i].z << "\n";
    }
    std::cout << std::endl;
}

