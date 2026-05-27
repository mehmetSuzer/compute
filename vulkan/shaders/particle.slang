
struct Particle
{
	float2 position;
	float2 velocity;
    float4 color;
};

struct UniformBuffer
{
    float deltaTime;
};
ConstantBuffer<UniformBuffer> ubo;

StructuredBuffer<Particle> particlesIn;
RWStructuredBuffer<Particle> particlesOut;

[shader("compute")]
[numthreads(256, 1, 1)]
void compMain(uint3 threadId: SV_DispatchThreadID)
{
    uint index = threadId.x;

    particlesOut[index].position = particlesIn[index].position + particlesIn[index].velocity * ubo.deltaTime;
    particlesOut[index].velocity = particlesIn[index].velocity;

    if ((particlesOut[index].position.x <= -1.0) || (particlesOut[index].position.x >= 1.0))
    {
        particlesOut[index].velocity.x = -particlesOut[index].velocity.x;
    }
    if ((particlesOut[index].position.y <= -1.0) || (particlesOut[index].position.y >= 1.0))
    {
        particlesOut[index].velocity.y = -particlesOut[index].velocity.y;
    }
}

