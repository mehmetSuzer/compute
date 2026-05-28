
#pragma once

#include <cmath>
#include <cuda_runtime.h>

#ifndef M_PI
    #define M_PI 3.14159265358979323846f
#endif

// max(radius - distance, 0.0)
class MaxKernel final
{
public:
    static constexpr float RADIUS = 1.0f;

private:
    static constexpr float INV_VOLUME = 3.0f / (M_PI * RADIUS * RADIUS * RADIUS * RADIUS);

public:
    static constexpr float ZERO_DISTANCE_W = INV_VOLUME * RADIUS;
    static constexpr float ZERO_DISTANCE_W_DRV = -INV_VOLUME;

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float W(float distance) noexcept
    {
        const float factor = RADIUS - distance;
        return INV_VOLUME * factor;   
    }

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float WDrv(float distance) noexcept
    {
        (void)distance;
        return -INV_VOLUME;
    }
};

// max((radius - distance)^3, 0.0)
class MaxCubeKernel final
{
public:
    static constexpr float RADIUS = 1.0f;

private:
    static constexpr float INV_VOLUME = 15.0f / (M_PI * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS);
    
public:
    static constexpr float ZERO_DISTANCE_W = INV_VOLUME * RADIUS * RADIUS * RADIUS;
    static constexpr float ZERO_DISTANCE_W_DRV = -3.0f * INV_VOLUME * RADIUS * RADIUS;

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float W(float distance) noexcept
    {
        const float factor = RADIUS - distance;
        return INV_VOLUME * factor * factor * factor;
    }

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float WDrv(float distance) noexcept
    {
        const float factor = RADIUS - distance;
        return -3.0f * INV_VOLUME * factor * factor;
    }
};

// max((radius^2 - distance^2)^3, 0.0)
class Poly6Kernel final
{
public:
    static constexpr float RADIUS = 1.0f;

private:
    static constexpr float INV_VOLUME = 315.0f / (64.0f * M_PI * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS);

public:
    static constexpr float ZERO_DISTANCE_W = INV_VOLUME * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS;
    static constexpr float ZERO_DISTANCE_W_DRV = 0.0f;

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float W(float distance) noexcept
    {
        const float factor = RADIUS * RADIUS - distance * distance;
        return INV_VOLUME * factor * factor * factor;
    }

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float WDrv(float distance) noexcept
    {
        const float factor = RADIUS * RADIUS - distance * distance;
        return -6.0f * INV_VOLUME * distance * factor * factor;
    }
};

// max((radius - distance)^4 * (radius + 4 * distance), 0.0)
class WendlandC2Kernel final
{
public:
    static constexpr float RADIUS = 1.0f;

private:
    static constexpr float INV_VOLUME = 21.0f / (2.0f * M_PI * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS);

public:
    static constexpr float ZERO_DISTANCE_W = INV_VOLUME * RADIUS * RADIUS * RADIUS * RADIUS * RADIUS;
    static constexpr float ZERO_DISTANCE_W_DRV = 0.0f;

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float W(float distance) noexcept
    {
        const float factor = RADIUS - distance;
        const float factor2 = factor * factor;
        const float factor4 = factor2 * factor2;
        return INV_VOLUME * factor4 * (RADIUS + 4.0f * distance);
    }

    // Assumes that distance < RADIUS
    __host__ __device__ static inline float WDrv(float distance) noexcept
    {
        const float factor = RADIUS - distance;
        const float factor3 = factor * factor * factor;
        return -20.0f * INV_VOLUME * distance * factor3;
    }
};

