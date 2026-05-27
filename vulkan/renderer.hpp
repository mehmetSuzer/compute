
#pragma once

#include <vector>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

class Renderer final
{
private:
	VkInstance               m_instance       = VK_NULL_HANDLE;
#ifndef NDEBUG
    VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;
#endif
	VkSurfaceKHR             m_surface        = VK_NULL_HANDLE;
	VkPhysicalDevice         m_physicalDevice = VK_NULL_HANDLE;
	VkDevice                 m_device         = VK_NULL_HANDLE;
	VkQueue                  m_queue          = VK_NULL_HANDLE;

	VkSwapchainKHR           m_swapchain = VK_NULL_HANDLE;
	VkSurfaceFormatKHR       m_swapchainSurfaceFormat;
	VkExtent2D               m_swapchainExtent;
    std::vector<VkImage>     m_swapchainImages;
	std::vector<VkImageView> m_swapchainImageViews;

    VkPipelineLayout m_graphicsPipelineLayout = VK_NULL_HANDLE;
	VkPipeline       m_graphicsPipeline       = VK_NULL_HANDLE;

	VkDescriptorSetLayout m_computeDescriptorSetLayout = VK_NULL_HANDLE;
	VkPipelineLayout      m_computePipelineLayout      = VK_NULL_HANDLE;
	VkPipeline            m_computePipeline            = VK_NULL_HANDLE;

	std::vector<VkBuffer>       m_shaderStorageBuffers;
	std::vector<VkDeviceMemory> m_shaderStorageBuffersMemory;

	std::vector<VkBuffer>       m_uniformBuffers;
	std::vector<VkDeviceMemory> m_uniformBuffersMemory;
	std::vector<void*>          m_uniformBuffersMapped;

	VkDescriptorPool             m_descriptorPool = VK_NULL_HANDLE;
	std::vector<VkDescriptorSet> m_computeDescriptorSets;

	VkCommandPool                m_commandPool = VK_NULL_HANDLE;
	std::vector<VkCommandBuffer> m_commandBuffers;
	std::vector<VkCommandBuffer> m_computeCommandBuffers;

	std::vector<VkSemaphore> m_imageAvailableSemaphores;
	std::vector<VkSemaphore> m_renderFinishedSemaphores;
	VkSemaphore              m_computeTimelineSemaphore;

	uint64_t             m_timelineValue = 0ul;
	std::vector<VkFence> m_inFlightFences;
	uint32_t             m_frameIndex    = 0u;

	bool m_framebufferResized = false;

	size_t m_particleCount = 0ul;

	static constexpr size_t MAX_FRAMES_IN_FLIGHT = 2ul;
    static const std::vector<const char*> requiredDeviceExtensions;

    static bool AreLayersSupported(const std::vector<const char*>& layers, const std::vector<VkLayerProperties>& supportedLayers) noexcept;
    static bool AreInstanceLayersSupported(const std::vector<const char*>& layers) noexcept;
    static bool AreDeviceLayersSupported(VkPhysicalDevice physicalDevice, const std::vector<const char*>& layers) noexcept;

    static bool AreExtensionsSupported(const std::vector<const char*>& extensions, const std::vector<VkExtensionProperties>& supportedExtensions) noexcept;
    static bool AreInstanceExtensionsSupported(const std::vector<const char*>& extensions) noexcept;
    static bool AreDeviceExtensionsSupported(VkPhysicalDevice physicalDevice, const std::vector<const char*>& extensions) noexcept;

#ifndef NDEBUG
	static VKAPI_ATTR VkBool32 VKAPI_CALL DebugMessengerCallback(
    	VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    	VkDebugUtilsMessageTypeFlagsEXT messageTypes,
    	const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
    	void* userData);
#endif

    static uint32_t GetQueueFamilyIndex(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VkQueueFlags requiredQueueFlags) noexcept;
    static bool DoesPhysicalDeviceMeetRequirements(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VkQueueFlags requiredQueueFlags) noexcept;

	static std::vector<uint32_t> ReadSPV(const std::string& filePath);

    void CreateInstance();
    void DestroyInstance() noexcept;

#ifndef NDEBUG
	void CreateDebugMessenger();
	void DestroyDebugMessenger();
#endif

    void CreateSurface(GLFWwindow* window) noexcept;
    void DestroySurface() noexcept;

	void SelectPhysicalDevice();
    void DeselectPhysicalDevice() noexcept;

	void CreateDevice() noexcept;
    void DestroyDevice() noexcept;

	void CreateSwapchain(GLFWwindow* window) noexcept;
    void DestroySwapchain() noexcept;
	void RecreateSwapchain(GLFWwindow* window);

	VkShaderModule CreateShaderModule(const std::string& shaderPath);
	void DestroyShaderModule(VkShaderModule shaderModule);

	void CreateGraphicsPipeline(const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
    void DestroyGraphicsPipeline();

    void CreateComputeDescriptorSetLayout();
    void DestroyComputeDescriptorSetLayout();

	void CreateComputePipeline(const std::string& computeShaderPath);
    void DestroyComputePipeline();

	void CreateCommandPool();
    void DestroyCommandPool();

	uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
	std::pair<VkBuffer, VkDeviceMemory> CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memoryPropertyFlags);

	VkCommandBuffer BeginSingleTimeCommands();
	void EndSingleTimeCommands(const VkCommandBuffer& commandBuffer);

	void CopyBuffer(const VkBuffer& srcBuffer, const VkBuffer& dstBuffer, VkDeviceSize size);

	void CreateShaderStorageBuffers(GLFWwindow* window);
	void DestroyShaderStorageBuffers();

	void CreateUniformBuffers();
    void DestroyUniformBuffers();
	void UpdateUniformBuffer(uint32_t currentImage, double deltaTime);

	void CreateDescriptorPool();
    void DestroyDescriptorPool();

	void CreateComputeDescriptorSets();
    void DestroyComputeDescriptorSets();

	void CreateCommandBuffers();
    void DestroyCommandBuffers();

	void CreateComputeCommandBuffers();
    void DestroyComputeCommandBuffers();

	void RecordCommandBuffer(uint32_t imageIndex);
	void TransitionImageLayout(
    	uint32_t              imageIndex,
    	VkImageLayout         oldLayout,
    	VkImageLayout         newLayout,
    	VkAccessFlags2        srcAccessMask,
    	VkAccessFlags2        dstAccessMask,
    	VkPipelineStageFlags2 srcStageMask,
    	VkPipelineStageFlags2 dstStageMask);
	void RecordComputeCommandBuffer();

	void CreateSyncObjects();
    void DestroySyncObjects();

public:
	Renderer(
    	GLFWwindow* window, 
    	const std::string& vertexShaderPath, 
    	const std::string& fragmentShaderPath,
    	const std::string& computeShaderPath,
		size_t particleCount);

    ~Renderer() noexcept;

	void DrawFrame(GLFWwindow* window, double deltaTime);

	void SetFramebufferResized() noexcept;
};
