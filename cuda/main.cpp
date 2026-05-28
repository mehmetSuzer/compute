
#include <random>
#include <chrono>
#include <iostream>
#include "kernel.hpp"
#include "solver.hpp"

typedef Poly6Kernel Kernel;

int main()
{
    constexpr int32_t SIZE = 8u;
    constexpr float SPACING = 0.1f;
    constexpr float STEP_TIME = 0.01f;

    constexpr int32_t PARTICLE_COUNT = SIZE * SIZE * SIZE;
    constexpr float PARTICLE_SPACING = 2.0f * ParticlePool::PARTICLE_RADIUS + SPACING;

    ParticlePool particlePool(PARTICLE_COUNT);
    Solver<Kernel> solver;

    {
        int32_t i = 0;
        for (int32_t z = -SIZE/2; z < (SIZE+1)/2; ++z)
        {
            for (int32_t y = -SIZE/2; y < (SIZE+1)/2; ++y)
            {
                for (int32_t x = -SIZE/2; x < (SIZE+1)/2; ++x)
                {
                    particlePool.positions[i++] = make_float3(x, y, z) * PARTICLE_SPACING;
                }
            }
        }
    }

    particlePool.CopyToGPU();

    auto lastFrameTime = std::chrono::high_resolution_clock::now();
    uint32_t frameCount = 0u;

    constexpr uint32_t ITERATION_COUNT = 10000u;

    for (uint32_t i = 0u; i < ITERATION_COUNT; ++i)
    {
        frameCount++;
        if (frameCount >= 1000u)
        {
            auto currFrameTime = std::chrono::high_resolution_clock::now();
            auto deltaFrameTime = std::chrono::duration_cast<std::chrono::milliseconds>(currFrameTime - lastFrameTime);
            lastFrameTime = currFrameTime;

            std::cout << "FPS: " << 1000.0 * static_cast<double>(frameCount) / deltaFrameTime.count() << std::endl;
            frameCount = 0u;
        }

        solver.Step(particlePool, STEP_TIME);
    }

    particlePool.CopyToCPU();
    particlePool.PrintState();

    return 0;
}

