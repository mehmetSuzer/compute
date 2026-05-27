
#pragma once

#include <array>
#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

struct Particle
{
	glm::vec2 position;
	glm::vec2 velocity;
	glm::vec4 colour;

	static constexpr VkVertexInputBindingDescription GetBindingDescription() noexcept
	{
		return {
			.binding = 0u,
			.stride = sizeof(Particle), 
			.inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
		};
	}

	static constexpr std::array<VkVertexInputAttributeDescription, 2ul> GetAttributeDescriptions() noexcept
	{
		return {
		    VkVertexInputAttributeDescription{
				.location = 0u,
				.binding = 0u,
				.format = VK_FORMAT_R32G32_SFLOAT,
				.offset = offsetof(Particle, position),
			},
		    VkVertexInputAttributeDescription{
				.location = 1u,
				.binding = 0u,
				.format = VK_FORMAT_R32G32B32A32_SFLOAT, 
				.offset = offsetof(Particle, colour),
			},
		};
	}
};

