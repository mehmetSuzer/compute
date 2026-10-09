
#include <array>
#include <random>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <glm/gtc/constants.hpp>
#include "particle.hpp"
#include "uniform_buffer.hpp"
#include "renderer.hpp"

#define VULKAN_API_MAJOR 1u
#define VULKAN_API_MINOR 4u

const std::vector<const char*> Renderer::requiredDeviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

bool Renderer::AreLayersSupported(const std::vector<const char*>& layers, const std::vector<VkLayerProperties>& supportedLayers) noexcept
{
    return std::all_of(layers.begin(), layers.end(), [&supportedLayers](const char* layer) {
        return std::any_of(supportedLayers.begin(), supportedLayers.end(), [&layer](const VkLayerProperties& supportedLayer) {
            return std::strcmp(layer, supportedLayer.layerName) == 0;
        });
    });
}

bool Renderer::AreInstanceLayersSupported(const std::vector<const char*>& layers) noexcept
{
    uint32_t supportedInstanceLayerCount = 0u;
    vkEnumerateInstanceLayerProperties(&supportedInstanceLayerCount, nullptr);

    std::vector<VkLayerProperties> supportedInstanceLayers(static_cast<size_t>(supportedInstanceLayerCount));
    vkEnumerateInstanceLayerProperties(&supportedInstanceLayerCount, supportedInstanceLayers.data());
    
    return AreLayersSupported(layers, supportedInstanceLayers);
}

bool Renderer::AreDeviceLayersSupported(VkPhysicalDevice physicalDevice, const std::vector<const char*>& layers) noexcept
{
    uint32_t supportedDeviceLayerCount = 0u;
    vkEnumerateDeviceLayerProperties(physicalDevice, &supportedDeviceLayerCount, nullptr);

    std::vector<VkLayerProperties> supportedDeviceLayers(static_cast<size_t>(supportedDeviceLayerCount));
    vkEnumerateDeviceLayerProperties(physicalDevice, &supportedDeviceLayerCount, supportedDeviceLayers.data());

    return AreLayersSupported(layers, supportedDeviceLayers);
}

bool Renderer::AreExtensionsSupported(const std::vector<const char*>& extensions, const std::vector<VkExtensionProperties>& supportedExtensions) noexcept
{
    return std::all_of(extensions.begin(), extensions.end(), [&supportedExtensions](const char* extension) {
        return std::any_of(supportedExtensions.begin(), supportedExtensions.end(), [extension](const VkExtensionProperties& supportedExtension) {
            return std::strcmp(extension, supportedExtension.extensionName) == 0;
        });
    });
}

bool Renderer::AreInstanceExtensionsSupported(const std::vector<const char*>& extensions) noexcept
{
    uint32_t supportedInstanceExtensionCount = 0u;
    vkEnumerateInstanceExtensionProperties(nullptr, &supportedInstanceExtensionCount, nullptr);

    std::vector<VkExtensionProperties> supportedInstanceExtensions(static_cast<size_t>(supportedInstanceExtensionCount));
    vkEnumerateInstanceExtensionProperties(nullptr, &supportedInstanceExtensionCount, supportedInstanceExtensions.data());
    
    return AreExtensionsSupported(extensions, supportedInstanceExtensions);
}

bool Renderer::AreDeviceExtensionsSupported(VkPhysicalDevice physicalDevice, const std::vector<const char*>& extensions) noexcept
{
    uint32_t supportedDeviceExtensionCount = 0u;
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &supportedDeviceExtensionCount, nullptr);

    std::vector<VkExtensionProperties> supportedDeviceExtensions(static_cast<size_t>(supportedDeviceExtensionCount));
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &supportedDeviceExtensionCount, supportedDeviceExtensions.data());

    return AreExtensionsSupported(extensions, supportedDeviceExtensions);
}

#ifndef NDEBUG
VKAPI_ATTR VkBool32 VKAPI_CALL Renderer::DebugMessengerCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageTypes,
    const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
    void* userData)
{
    (void)userData;

    std::string types = "";
    if (messageTypes & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT)                 { types += "General ";                }
    if (messageTypes & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)              { types += "Validation ";             }
    if (messageTypes & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)             { types += "Performance ";            }
    if (messageTypes & VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT)  { types += "Device-address-binding "; }
    if (types.empty())                                                              { types  = "Unknown message type ";   }

    std::string severity = "";
    switch (messageSeverity)
    {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT: severity = "verbose ";  break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:    severity = "info ";     break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT: severity = "warning ";  break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:   severity = "error ";    break;
        default:                                              severity = "unknown ";
    }

    std::cout << types << severity << callbackData->pMessage << std::endl;

    return VK_FALSE;
}
#endif

#define QUEUE_FAMILY_INDEX_NOT_FOUND UINT32_MAX

uint32_t Renderer::GetQueueFamilyIndex(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VkQueueFlags requiredQueueFlags) noexcept
{
    uint32_t queueFamilyPropertyCount = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyPropertyCount, nullptr);

    std::vector<VkQueueFamilyProperties2> queueFamilyProperties(static_cast<size_t>(queueFamilyPropertyCount));
    for (VkQueueFamilyProperties2& queueFamilyProperty : queueFamilyProperties)
    {
        queueFamilyProperty.sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2;
    }
    vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamilyPropertyCount, queueFamilyProperties.data());

    uint32_t queueFamilyIndex = QUEUE_FAMILY_INDEX_NOT_FOUND;
    for (uint32_t i = 0u; i < queueFamilyPropertyCount; ++i)
    {
        VkBool32 isSurfaceSupported = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &isSurfaceSupported);

        if ((queueFamilyProperties[i].queueFamilyProperties.queueFlags & requiredQueueFlags) == requiredQueueFlags && isSurfaceSupported)
        {
            queueFamilyIndex = i;
            break;
        }
    }

    return queueFamilyIndex;
}

bool Renderer::DoesPhysicalDeviceMeetRequirements(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, VkQueueFlags requiredQueueFlags) noexcept
{
    VkPhysicalDeviceProperties2 physicalDeviceProperties = {};
    physicalDeviceProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;

    vkGetPhysicalDeviceProperties2(physicalDevice, &physicalDeviceProperties);

    if (physicalDeviceProperties.properties.apiVersion < VK_MAKE_API_VERSION(0, VULKAN_API_MAJOR, VULKAN_API_MINOR, 0))
    {
        return false;
    }

    if (GetQueueFamilyIndex(physicalDevice, surface, requiredQueueFlags) == QUEUE_FAMILY_INDEX_NOT_FOUND)
    {
        return false;
    }

    if (!AreDeviceExtensionsSupported(physicalDevice, requiredDeviceExtensions))
    {
        return false;
    }

    VkPhysicalDeviceVulkan13Features physicalDeviceVulkan13Features = {};
    physicalDeviceVulkan13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

    VkPhysicalDeviceVulkan12Features physicalDeviceVulkan12Features = {};
    physicalDeviceVulkan12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    physicalDeviceVulkan12Features.pNext = &physicalDeviceVulkan13Features;

    VkPhysicalDeviceFeatures2 physicalDeviceVulkan10Features = {};
    physicalDeviceVulkan10Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    physicalDeviceVulkan10Features.pNext = &physicalDeviceVulkan12Features;

    vkGetPhysicalDeviceFeatures2(physicalDevice, &physicalDeviceVulkan10Features);

    if (!physicalDeviceVulkan13Features.synchronization2)
    {
        return false;
    }

    if (!physicalDeviceVulkan13Features.dynamicRendering)
    {
        return false;
    }

    if (!physicalDeviceVulkan12Features.descriptorIndexing)
    {
        return false;
    }

    if (!physicalDeviceVulkan12Features.shaderSampledImageArrayNonUniformIndexing)
    {
        return false;
    }

    if (!physicalDeviceVulkan12Features.descriptorBindingVariableDescriptorCount)
    {
        return false;
    }

    if (!physicalDeviceVulkan12Features.runtimeDescriptorArray)
    {
        return false;
    }

    if (!physicalDeviceVulkan12Features.bufferDeviceAddress)
    {
        return false;
    }

    return true;
}

std::vector<uint32_t> Renderer::ReadSPV(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::ate | std::ios::binary);
    if (!file.is_open())
    {
        throw std::runtime_error("Failed to open SPIR-V file: " + filePath);
    }

    size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0);

    if (fileSize % 4ul != 0ul)
    {
        throw std::runtime_error("SPIR-V file size is invalid (not a multiple of 4): " + filePath);
    }

    std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));

    file.read(reinterpret_cast<char*>(buffer.data()), fileSize);
    file.close();

    return buffer;
}

void Renderer::CreateInstance()
{
    const std::vector<const char*> requiredInstanceLayers = {
    #ifndef NDEBUG
        "VK_LAYER_KHRONOS_validation",
    #endif
    };
    
    if (!AreInstanceLayersSupported(requiredInstanceLayers))
    {
        throw std::runtime_error("Not all instance layers are supported");
    }

    uint32_t requiredPlatformInstanceExtensionCount = 0u;
    const char** requiredPlatformInstanceExtensions = glfwGetRequiredInstanceExtensions(&requiredPlatformInstanceExtensionCount);

    std::vector<const char*> requiredInstanceExtensions = {
        VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME,
    #ifndef NDEBUG
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
    #endif
    #ifdef __APPLE__
        VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME,
    #endif
    };

    for (uint32_t i = 0u; i < requiredPlatformInstanceExtensionCount; ++i)
    {
        requiredInstanceExtensions.push_back(requiredPlatformInstanceExtensions[i]);
    }

    if (!AreInstanceExtensionsSupported(requiredInstanceExtensions))
    {
        throw std::runtime_error("Not all required instance extensions are supported");
    }

    VkApplicationInfo applicationInfo = {};
    applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    applicationInfo.pApplicationName = "Vulkan Engine";
    applicationInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    applicationInfo.pEngineName = "No Engine";
    applicationInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    applicationInfo.apiVersion = VK_MAKE_API_VERSION(0, VULKAN_API_MAJOR, VULKAN_API_MINOR, 0);

    VkInstanceCreateInfo instanceCreateInfo = {};
    instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceCreateInfo.pApplicationInfo = &applicationInfo;
    instanceCreateInfo.enabledLayerCount = static_cast<uint32_t>(requiredInstanceLayers.size());
    instanceCreateInfo.ppEnabledLayerNames = requiredInstanceLayers.data();
    instanceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(requiredInstanceExtensions.size());
    instanceCreateInfo.ppEnabledExtensionNames = requiredInstanceExtensions.data();
    #ifdef __APPLE__
        instanceCreateInfo.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    #endif

    vkCreateInstance(&instanceCreateInfo, nullptr, &m_instance);
}

void Renderer::DestroyInstance() noexcept
{
    if (m_instance != VK_NULL_HANDLE)
    {    
        vkDestroyInstance(m_instance, nullptr);
        m_instance = VK_NULL_HANDLE;
    }
}

#ifndef NDEBUG
void Renderer::CreateDebugMessenger()
{
    const VkDebugUtilsMessageSeverityFlagsEXT debugMessageSeverityFlags = 
        // VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        // VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT    |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

    const VkDebugUtilsMessageTypeFlagsEXT debugMessageTypeFlags = 
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT                 |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT             |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT              |
        VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT;
    
    VkDebugUtilsMessengerCreateInfoEXT debugMessengerCreateInfo = {};
    debugMessengerCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    debugMessengerCreateInfo.messageSeverity = debugMessageSeverityFlags;
    debugMessengerCreateInfo.messageType = debugMessageTypeFlags;
    debugMessengerCreateInfo.pfnUserCallback = DebugMessengerCallback;

    PFN_vkCreateDebugUtilsMessengerEXT createDebugUtilsMessengerEXT = 
        (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT");

    if (createDebugUtilsMessengerEXT == nullptr)
    {
        throw std::runtime_error("Failed to find vkCreateDebugUtilsMessengerEXT");
    }

    createDebugUtilsMessengerEXT(m_instance, &debugMessengerCreateInfo, nullptr, &m_debugMessenger);
}

void Renderer::DestroyDebugMessenger()
{
    if (m_debugMessenger != VK_NULL_HANDLE)
    {
        PFN_vkDestroyDebugUtilsMessengerEXT destroyDebugUtilsMessengerEXT = 
            (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT");

        if (destroyDebugUtilsMessengerEXT == nullptr)
        {
            throw std::runtime_error("Failed to find vkDestroyDebugUtilsMessengerEXT");
        }

        destroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr);
        m_debugMessenger = VK_NULL_HANDLE;
    }
}
#endif

void Renderer::CreateSurface(GLFWwindow* window) noexcept
{
    glfwCreateWindowSurface(m_instance, window, nullptr, &m_surface);
}

void Renderer::DestroySurface() noexcept
{
    if (m_surface != VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
        m_surface = VK_NULL_HANDLE;
    }
}

void Renderer::SelectPhysicalDevice()
{
    uint32_t physicalDeviceCount = 0u;
    vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, nullptr);

    if (physicalDeviceCount == 0u)
    {
        throw std::runtime_error("Failed to find GPUs with Vulkan support");
    }

    std::vector<VkPhysicalDevice> physicalDevices(static_cast<size_t>(physicalDeviceCount));
    vkEnumeratePhysicalDevices(m_instance, &physicalDeviceCount, physicalDevices.data());

    std::vector<uint32_t> physicalDeviceScores(static_cast<size_t>(physicalDeviceCount));

    std::vector<VkPhysicalDeviceProperties2> physicalDeviceProperties(static_cast<size_t>(physicalDeviceCount));
    for (VkPhysicalDeviceProperties2& physicalDeviceProperty : physicalDeviceProperties)
    {
        physicalDeviceProperty.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    }

    for (uint32_t i = 0u; i < physicalDeviceCount; ++i)
    {
        const VkQueueFlags requiredQueueFlags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
        if (!DoesPhysicalDeviceMeetRequirements(physicalDevices[i], m_surface, requiredQueueFlags))
        {
            continue;
        }

        vkGetPhysicalDeviceProperties2(physicalDevices[i], &physicalDeviceProperties[i]);
        switch (physicalDeviceProperties[i].properties.deviceType)
        {
            case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:      physicalDeviceScores[i] += 100u;    break;
            case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:    physicalDeviceScores[i] += 50u;     break;
            case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:       physicalDeviceScores[i] += 10u;     break;
            case VK_PHYSICAL_DEVICE_TYPE_CPU:               physicalDeviceScores[i] += 1u;      break;
            default:                                        physicalDeviceScores[i] += 0u;      break;
        }
    }

    const uint32_t highestScoreIndex = std::distance(physicalDeviceScores.begin(), std::max_element(physicalDeviceScores.begin(), physicalDeviceScores.end()));
    if (physicalDeviceScores[highestScoreIndex] == 0u)
    {
        throw std::runtime_error("Failed to find a GPU supporting all required features");
    }

    m_physicalDevice = physicalDevices[highestScoreIndex];
}

void Renderer::DeselectPhysicalDevice() noexcept
{
    m_physicalDevice = VK_NULL_HANDLE;
}

void Renderer::CreateDevice() noexcept
{
    const VkQueueFlags requiredQueueFlags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
    const uint32_t queueFamilyIndex = GetQueueFamilyIndex(m_physicalDevice, m_surface, requiredQueueFlags);
    const float queuePriorities = 1.0f;

    VkDeviceQueueCreateInfo deviceQueueCreateInfo = {};
    deviceQueueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    deviceQueueCreateInfo.queueFamilyIndex = queueFamilyIndex;
    deviceQueueCreateInfo.queueCount = 1u;
    deviceQueueCreateInfo.pQueuePriorities = &queuePriorities;

    VkPhysicalDeviceVulkan13Features physicalDeviceVulkan13Features = {};
    physicalDeviceVulkan13Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    physicalDeviceVulkan13Features.synchronization2 = VK_TRUE;
    physicalDeviceVulkan13Features.dynamicRendering = VK_TRUE;

    VkPhysicalDeviceVulkan12Features physicalDeviceVulkan12Features = {};
    physicalDeviceVulkan12Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    physicalDeviceVulkan12Features.pNext = &physicalDeviceVulkan13Features;
    physicalDeviceVulkan12Features.descriptorIndexing = VK_TRUE;
    physicalDeviceVulkan12Features.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    physicalDeviceVulkan12Features.descriptorBindingVariableDescriptorCount = VK_TRUE;
    physicalDeviceVulkan12Features.runtimeDescriptorArray = VK_TRUE;
    physicalDeviceVulkan12Features.bufferDeviceAddress = VK_TRUE;
    physicalDeviceVulkan12Features.timelineSemaphore = VK_TRUE;

    VkPhysicalDeviceFeatures2 physicalDeviceVulkan10Features = {};
    physicalDeviceVulkan10Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    physicalDeviceVulkan10Features.pNext = &physicalDeviceVulkan12Features;

    VkDeviceCreateInfo deviceCreateInfo = {};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.pNext = &physicalDeviceVulkan10Features;
    deviceCreateInfo.queueCreateInfoCount = 1u;
    deviceCreateInfo.pQueueCreateInfos = &deviceQueueCreateInfo;
    deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtensions.size());
    deviceCreateInfo.ppEnabledExtensionNames = requiredDeviceExtensions.data();

    vkCreateDevice(m_physicalDevice, &deviceCreateInfo, nullptr, &m_device);
    vkGetDeviceQueue(m_device, queueFamilyIndex, 0, &m_queue);
}

void Renderer::DestroyDevice() noexcept
{
    if (m_device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(m_device, nullptr);
        m_device = VK_NULL_HANDLE;
    }
}

void Renderer::CreateSwapchain(GLFWwindow* window) noexcept
{
    VkPhysicalDeviceSurfaceInfo2KHR physicalDeviceSurfaceInfo = {};
    physicalDeviceSurfaceInfo.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR;
    physicalDeviceSurfaceInfo.surface = m_surface;

    uint32_t surfaceFormatCount = 0u;
    vkGetPhysicalDeviceSurfaceFormats2KHR(m_physicalDevice, &physicalDeviceSurfaceInfo, &surfaceFormatCount, nullptr);

    std::vector<VkSurfaceFormat2KHR> surfaceFormats(static_cast<size_t>(surfaceFormatCount));
    for (VkSurfaceFormat2KHR& surfaceFormat : surfaceFormats)
    {
        surfaceFormat.sType = VK_STRUCTURE_TYPE_SURFACE_FORMAT_2_KHR;
    }
    vkGetPhysicalDeviceSurfaceFormats2KHR(m_physicalDevice, &physicalDeviceSurfaceInfo, &surfaceFormatCount, surfaceFormats.data());

    VkSurfaceFormat2KHR swapchainSurfaceFormat = surfaceFormats[0];
    for (const VkSurfaceFormat2KHR& surfaceFormat : surfaceFormats)
    {
        if (surfaceFormat.surfaceFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
            surfaceFormat.surfaceFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            swapchainSurfaceFormat = surfaceFormat;
            break;
        }
    }

    uint32_t presentModeCount = 0u;
    vkGetPhysicalDeviceSurfacePresentModesKHR(m_physicalDevice, m_surface, &presentModeCount, nullptr);

    std::vector<VkPresentModeKHR> presentModes(static_cast<size_t>(presentModeCount));
    vkGetPhysicalDeviceSurfacePresentModesKHR(m_physicalDevice, m_surface, &presentModeCount, presentModes.data());

    const VkPresentModeKHR swapchainPresentMode =
        (std::find(presentModes.begin(), presentModes.end(), VK_PRESENT_MODE_MAILBOX_KHR) != presentModes.end()) ? VK_PRESENT_MODE_MAILBOX_KHR :
        (std::find(presentModes.begin(), presentModes.end(), VK_PRESENT_MODE_FIFO_KHR)    != presentModes.end()) ? VK_PRESENT_MODE_FIFO_KHR    : presentModes[0];

    VkSurfaceCapabilities2KHR surfaceCapabilities = {};
    surfaceCapabilities.sType = VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR;

    vkGetPhysicalDeviceSurfaceCapabilities2KHR(m_physicalDevice, &physicalDeviceSurfaceInfo, &surfaceCapabilities);

    VkExtent2D swapchainExtent = surfaceCapabilities.surfaceCapabilities.currentExtent;
    const bool isSurfaceSizeFlexible = swapchainExtent.width == UINT32_MAX || swapchainExtent.height == UINT32_MAX;
    if (isSurfaceSizeFlexible)
    {
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);

        const VkExtent2D minExtent = surfaceCapabilities.surfaceCapabilities.minImageExtent;
        const VkExtent2D maxExtent = surfaceCapabilities.surfaceCapabilities.maxImageExtent;
        
        swapchainExtent.width  = std::clamp<uint32_t>(static_cast<uint32_t>(width),  minExtent.width,  maxExtent.width);
        swapchainExtent.height = std::clamp<uint32_t>(static_cast<uint32_t>(height), minExtent.height, maxExtent.height);
    }

    const uint32_t minImageCountPreferred = 3u;
    uint32_t swapchainMinImageCount = std::max<uint32_t>(surfaceCapabilities.surfaceCapabilities.minImageCount, minImageCountPreferred);
    const bool isThereAnUpperLimitForImageCount = surfaceCapabilities.surfaceCapabilities.maxImageCount > 0u;
    if (isThereAnUpperLimitForImageCount && swapchainMinImageCount > surfaceCapabilities.surfaceCapabilities.maxImageCount)
    {
        swapchainMinImageCount = surfaceCapabilities.surfaceCapabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR swapchainCreateInfo = {};
    swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainCreateInfo.surface = m_surface;
    swapchainCreateInfo.minImageCount = swapchainMinImageCount;
    swapchainCreateInfo.imageFormat = swapchainSurfaceFormat.surfaceFormat.format;
    swapchainCreateInfo.imageColorSpace = swapchainSurfaceFormat.surfaceFormat.colorSpace;
    swapchainCreateInfo.imageExtent = swapchainExtent;
    swapchainCreateInfo.imageArrayLayers = 1u;
    swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    swapchainCreateInfo.preTransform = surfaceCapabilities.surfaceCapabilities.currentTransform;
    swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapchainCreateInfo.presentMode = swapchainPresentMode;
    swapchainCreateInfo.clipped = VK_TRUE;

    m_swapchainExtent = swapchainExtent;
    m_swapchainSurfaceFormat = swapchainSurfaceFormat.surfaceFormat;
    
    vkCreateSwapchainKHR(m_device, &swapchainCreateInfo, nullptr, &m_swapchain);

    uint32_t swapchainImageCount = 0u;
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, nullptr);

    m_swapchainImages.resize(static_cast<size_t>(swapchainImageCount));
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, m_swapchainImages.data());
    
    VkImageViewCreateInfo imageViewCreateInfo = {};
    imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    imageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    imageViewCreateInfo.format = swapchainSurfaceFormat.surfaceFormat.format;
    imageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    imageViewCreateInfo.subresourceRange.baseMipLevel = 0u;
    imageViewCreateInfo.subresourceRange.levelCount = 1u;
    imageViewCreateInfo.subresourceRange.baseArrayLayer = 0u;
    imageViewCreateInfo.subresourceRange.layerCount = 1u;
    imageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    imageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    imageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    imageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    m_swapchainImageViews.resize(static_cast<size_t>(swapchainImageCount));
    for (uint32_t i = 0u; i < swapchainImageCount; ++i)
    {
        imageViewCreateInfo.image = m_swapchainImages[i];
        vkCreateImageView(m_device, &imageViewCreateInfo, nullptr, &m_swapchainImageViews[i]);
    }
}

void Renderer::DestroySwapchain() noexcept
{
    vkDeviceWaitIdle(m_device);

    if (!m_swapchainImageViews.empty())
    {
        for (VkImageView& swapchainImageView : m_swapchainImageViews)
        {
            vkDestroyImageView(m_device, swapchainImageView, nullptr);
        }
        m_swapchainImageViews.clear();
    }

    if (m_swapchain != VK_NULL_HANDLE)
    {
        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }
}

void Renderer::RecreateSwapchain(GLFWwindow* window)
{
	int width = 0;
    int height = 0;
	glfwGetFramebufferSize(window, &width, &height);
	while (width == 0 || height == 0)
	{
		glfwGetFramebufferSize(window, &width, &height);
		glfwWaitEvents();
	}

    DestroySwapchain();
	CreateSwapchain(window);
}

VkShaderModule Renderer::CreateShaderModule(const std::string& shaderPath)
{
    const std::vector<uint32_t> shaderCode = ReadSPV(shaderPath);

    VkShaderModuleCreateInfo shaderModuleCreateInfo = {};
    shaderModuleCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shaderModuleCreateInfo.codeSize = shaderCode.size() * sizeof(uint32_t);
    shaderModuleCreateInfo.pCode = shaderCode.data();

    VkShaderModule shaderModule = VK_NULL_HANDLE;
    vkCreateShaderModule(m_device, &shaderModuleCreateInfo, nullptr, &shaderModule);

    return shaderModule;
}

void Renderer::DestroyShaderModule(VkShaderModule shaderModule)
{
    vkDestroyShaderModule(m_device, shaderModule, nullptr);
}

void Renderer::CreateGraphicsPipeline(const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
{
    VkShaderModule vertexShaderModule = CreateShaderModule(vertexShaderPath);
    VkShaderModule fragmentShaderModule = CreateShaderModule(fragmentShaderPath);

	VkPipelineShaderStageCreateInfo vertexShaderStageCreateInfo = {};
    vertexShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertexShaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertexShaderStageCreateInfo.module = vertexShaderModule;
    vertexShaderStageCreateInfo.pName = "main";

	VkPipelineShaderStageCreateInfo fragmentShaderStageCreateInfo = {};
    fragmentShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragmentShaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragmentShaderStageCreateInfo.module = fragmentShaderModule;
    fragmentShaderStageCreateInfo.pName = "main";

	const std::array<VkPipelineShaderStageCreateInfo, 2ul> pipelineShaderStageCreateInfos = {
        vertexShaderStageCreateInfo, 
        fragmentShaderStageCreateInfo,
    };

	const VkVertexInputBindingDescription vertexInputBindingDescription = Particle::GetBindingDescription();
	const std::array<VkVertexInputAttributeDescription, 2ul> vertexInputAttributeDescriptions = Particle::GetAttributeDescriptions();

	VkPipelineVertexInputStateCreateInfo pipelineVertexInputStateCreateInfo = {};
    pipelineVertexInputStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    pipelineVertexInputStateCreateInfo.vertexBindingDescriptionCount = 1u;
    pipelineVertexInputStateCreateInfo.pVertexBindingDescriptions = &vertexInputBindingDescription;
    pipelineVertexInputStateCreateInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexInputAttributeDescriptions.size());
    pipelineVertexInputStateCreateInfo.pVertexAttributeDescriptions = vertexInputAttributeDescriptions.data();

	VkPipelineInputAssemblyStateCreateInfo pipelineInputAssemblyStateCreateInfo = {};
    pipelineInputAssemblyStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    pipelineInputAssemblyStateCreateInfo.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    pipelineInputAssemblyStateCreateInfo.primitiveRestartEnable = VK_FALSE;

	VkPipelineViewportStateCreateInfo pipelineViewportStateCreateInfo ={};
    pipelineViewportStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    pipelineViewportStateCreateInfo.viewportCount = 1u; 
    pipelineViewportStateCreateInfo.scissorCount = 1u;

	VkPipelineRasterizationStateCreateInfo pipelineRasterisationStateCreateInfo = {};
    pipelineRasterisationStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	pipelineRasterisationStateCreateInfo.depthClampEnable = VK_FALSE;
	pipelineRasterisationStateCreateInfo.rasterizerDiscardEnable = VK_FALSE;
	pipelineRasterisationStateCreateInfo.polygonMode = VK_POLYGON_MODE_FILL;
	pipelineRasterisationStateCreateInfo.cullMode = VK_CULL_MODE_BACK_BIT;
	pipelineRasterisationStateCreateInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	pipelineRasterisationStateCreateInfo.depthBiasEnable = VK_FALSE;
	pipelineRasterisationStateCreateInfo.lineWidth = 1.0f;

	VkPipelineMultisampleStateCreateInfo pipelineMultisampleStateCreateInfo = {};
    pipelineMultisampleStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    pipelineMultisampleStateCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    pipelineMultisampleStateCreateInfo.sampleShadingEnable = VK_FALSE;

	VkPipelineColorBlendAttachmentState pipelineColourBlendAttachmentState = {};
	pipelineColourBlendAttachmentState.blendEnable = VK_TRUE;
	pipelineColourBlendAttachmentState.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
	pipelineColourBlendAttachmentState.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	pipelineColourBlendAttachmentState.colorBlendOp = VK_BLEND_OP_ADD;
	pipelineColourBlendAttachmentState.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	pipelineColourBlendAttachmentState.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
	pipelineColourBlendAttachmentState.alphaBlendOp = VK_BLEND_OP_ADD;
	pipelineColourBlendAttachmentState.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

	VkPipelineColorBlendStateCreateInfo pipelineColourBlendStateCreateInfo ={};
    pipelineColourBlendStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    pipelineColourBlendStateCreateInfo.logicOpEnable = VK_FALSE;
    pipelineColourBlendStateCreateInfo.logicOp = VK_LOGIC_OP_COPY;
    pipelineColourBlendStateCreateInfo.attachmentCount = 1u;
    pipelineColourBlendStateCreateInfo.pAttachments = &pipelineColourBlendAttachmentState;

	const std::array<VkDynamicState, 2ul> dynamicStates = {
	    VK_DYNAMIC_STATE_VIEWPORT,
	    VK_DYNAMIC_STATE_SCISSOR,
    };

	VkPipelineDynamicStateCreateInfo pipelineDynamicStateCreateInfo = {};
    pipelineDynamicStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    pipelineDynamicStateCreateInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
    pipelineDynamicStateCreateInfo.pDynamicStates = dynamicStates.data();

	VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {};
    pipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCreateInfo.setLayoutCount = 0u;
    pipelineLayoutCreateInfo.pushConstantRangeCount = 0u;

    vkCreatePipelineLayout(m_device, &pipelineLayoutCreateInfo, nullptr, &m_graphicsPipelineLayout);

    VkPipelineRenderingCreateInfo pipelineRenderingCreateInfo = {};
    pipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    pipelineRenderingCreateInfo.colorAttachmentCount = 1u;
    pipelineRenderingCreateInfo.pColorAttachmentFormats = &m_swapchainSurfaceFormat.format;

    VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo = {};
    graphicsPipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    graphicsPipelineCreateInfo.pNext = &pipelineRenderingCreateInfo;
    graphicsPipelineCreateInfo.stageCount = pipelineShaderStageCreateInfos.size();
    graphicsPipelineCreateInfo.pStages = pipelineShaderStageCreateInfos.data();
    graphicsPipelineCreateInfo.pVertexInputState = &pipelineVertexInputStateCreateInfo;
    graphicsPipelineCreateInfo.pInputAssemblyState = &pipelineInputAssemblyStateCreateInfo;
    graphicsPipelineCreateInfo.pViewportState = &pipelineViewportStateCreateInfo;
    graphicsPipelineCreateInfo.pRasterizationState = &pipelineRasterisationStateCreateInfo;
    graphicsPipelineCreateInfo.pMultisampleState = &pipelineMultisampleStateCreateInfo;
    graphicsPipelineCreateInfo.pColorBlendState = &pipelineColourBlendStateCreateInfo;
    graphicsPipelineCreateInfo.pDynamicState = &pipelineDynamicStateCreateInfo;
    graphicsPipelineCreateInfo.layout = m_graphicsPipelineLayout;
    graphicsPipelineCreateInfo.renderPass = nullptr;

    vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1u, &graphicsPipelineCreateInfo, nullptr, &m_graphicsPipeline);

    DestroyShaderModule(vertexShaderModule);
    DestroyShaderModule(fragmentShaderModule);
}

void Renderer::DestroyGraphicsPipeline()
{
    if (m_graphicsPipeline != VK_NULL_HANDLE)
    {
        vkDestroyPipeline(m_device, m_graphicsPipeline, nullptr);
        m_graphicsPipeline = VK_NULL_HANDLE;
    }

    if (m_graphicsPipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(m_device, m_graphicsPipelineLayout, nullptr);
        m_graphicsPipelineLayout = VK_NULL_HANDLE;
    }
}

void Renderer::CreateComputeDescriptorSetLayout()
{
    const std::array<VkDescriptorSetLayoutBinding, 3ul> descriptorSetLayoutBindings = {
        VkDescriptorSetLayoutBinding{
            .binding = 0u, 
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = 1u, 
            .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
            .pImmutableSamplers = nullptr,
        },
        VkDescriptorSetLayoutBinding{
            .binding = 1u, 
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = 1u, 
            .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
            .pImmutableSamplers = nullptr,
        },
        VkDescriptorSetLayoutBinding{
            .binding = 2u, 
            .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = 1u, 
            .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
            .pImmutableSamplers = nullptr,
        },
    };

	VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo = {};
    descriptorSetLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    descriptorSetLayoutCreateInfo.bindingCount = static_cast<uint32_t>(descriptorSetLayoutBindings.size());
    descriptorSetLayoutCreateInfo.pBindings = descriptorSetLayoutBindings.data();

    vkCreateDescriptorSetLayout(m_device, &descriptorSetLayoutCreateInfo, nullptr, &m_computeDescriptorSetLayout);
}

void Renderer::DestroyComputeDescriptorSetLayout()
{
    if (m_computeDescriptorSetLayout != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorSetLayout(m_device, m_computeDescriptorSetLayout, nullptr);
        m_computeDescriptorSetLayout = VK_NULL_HANDLE;
    }
}

void Renderer::CreateComputePipeline(const std::string& computeShaderPath)
{
    VkShaderModule computeShaderModule = CreateShaderModule(computeShaderPath);

	VkPipelineShaderStageCreateInfo computeShaderStageCreateInfo = {};
    computeShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    computeShaderStageCreateInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    computeShaderStageCreateInfo.module = computeShaderModule;
    computeShaderStageCreateInfo.pName = "main";

	VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {};
    pipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCreateInfo.setLayoutCount = 1u;
    pipelineLayoutCreateInfo.pSetLayouts = &m_computeDescriptorSetLayout;

    vkCreatePipelineLayout(m_device, &pipelineLayoutCreateInfo, nullptr, &m_computePipelineLayout);

	VkComputePipelineCreateInfo computePipelineCreateInfo = {};
    computePipelineCreateInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    computePipelineCreateInfo.stage = computeShaderStageCreateInfo;
    computePipelineCreateInfo.layout = m_computePipelineLayout;

    vkCreateComputePipelines(m_device, nullptr, 1u, &computePipelineCreateInfo, nullptr, &m_computePipeline);

    DestroyShaderModule(computeShaderModule);
}

void Renderer::DestroyComputePipeline()
{
    if (m_computePipeline != VK_NULL_HANDLE)
    {
        vkDestroyPipeline(m_device, m_computePipeline, nullptr);
        m_computePipeline = VK_NULL_HANDLE;
    }

    if (m_computePipelineLayout != VK_NULL_HANDLE)
    {
        vkDestroyPipelineLayout(m_device, m_computePipelineLayout, nullptr);
        m_computePipelineLayout = VK_NULL_HANDLE;
    }
}

void Renderer::CreateCommandPool()
{
    const VkQueueFlags requiredQueueFlags = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;

    VkCommandPoolCreateInfo commandPoolCreateInfo = {};
    commandPoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	commandPoolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	commandPoolCreateInfo.queueFamilyIndex = GetQueueFamilyIndex(m_physicalDevice, m_surface, requiredQueueFlags);

    vkCreateCommandPool(m_device, &commandPoolCreateInfo, nullptr, &m_commandPool);
}

void Renderer::DestroyCommandPool()
{
    if (m_commandPool != VK_NULL_HANDLE)
    {
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);
        m_commandPool = VK_NULL_HANDLE;
    }
}

uint32_t Renderer::FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
{
    VkPhysicalDeviceMemoryProperties2 physicalDeviceMemoryProperties = {};
    physicalDeviceMemoryProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
    vkGetPhysicalDeviceMemoryProperties2(m_physicalDevice, &physicalDeviceMemoryProperties);

	for (uint32_t i = 0u; i < physicalDeviceMemoryProperties.memoryProperties.memoryTypeCount; ++i)
	{
		if ((typeFilter & (1u << i)) && (physicalDeviceMemoryProperties.memoryProperties.memoryTypes[i].propertyFlags & properties) == properties)
		{
			return i;
		}
	}

	throw std::runtime_error("Failed to find a suitable memory type");
}

std::pair<VkBuffer, VkDeviceMemory> Renderer::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memoryPropertyFlags)
{
	VkBufferCreateInfo bufferCreateInfo = {};
    bufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferCreateInfo.size = size;
	bufferCreateInfo.usage = usage;
	bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkBuffer buffer = VK_NULL_HANDLE;
    vkCreateBuffer(m_device, &bufferCreateInfo, nullptr, &buffer);

    VkBufferMemoryRequirementsInfo2 bufferMemoryRequirementsInfo = {};
    bufferMemoryRequirementsInfo.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_REQUIREMENTS_INFO_2;
    bufferMemoryRequirementsInfo.buffer = buffer;

    VkMemoryRequirements2 memoryRequirements = {};
    memoryRequirements.sType = VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2;
    vkGetBufferMemoryRequirements2(m_device, &bufferMemoryRequirementsInfo, &memoryRequirements);

    VkMemoryAllocateInfo memoryAllocationInfo = {};
    memoryAllocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	memoryAllocationInfo.allocationSize = memoryRequirements.memoryRequirements.size;
	memoryAllocationInfo.memoryTypeIndex = FindMemoryType(memoryRequirements.memoryRequirements.memoryTypeBits, memoryPropertyFlags);

    VkDeviceMemory bufferMemory = VK_NULL_HANDLE;
    vkAllocateMemory(m_device, &memoryAllocationInfo, nullptr, &bufferMemory);

    VkBindBufferMemoryInfo bindBufferMemoryInfo = {};
    bindBufferMemoryInfo.sType = VK_STRUCTURE_TYPE_BIND_BUFFER_MEMORY_INFO;
    bindBufferMemoryInfo.buffer = buffer;
    bindBufferMemoryInfo.memory = bufferMemory;
    bindBufferMemoryInfo.memoryOffset = 0ul;
    vkBindBufferMemory2(m_device, 1u, &bindBufferMemoryInfo);

    return std::pair<VkBuffer, VkDeviceMemory>(buffer, bufferMemory);
}

VkCommandBuffer Renderer::BeginSingleTimeCommands()
{
	VkCommandBufferAllocateInfo commandBufferAllocateInfo = {};
    commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	commandBufferAllocateInfo.commandPool = m_commandPool;
	commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	commandBufferAllocateInfo.commandBufferCount = 1u;

    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(m_device, &commandBufferAllocateInfo, &commandBuffer);

	VkCommandBufferBeginInfo commandBufferBeginInfo = {};
    commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    commandBufferBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(commandBuffer, &commandBufferBeginInfo);

	return commandBuffer;
}

void Renderer::EndSingleTimeCommands(const VkCommandBuffer& commandBuffer)
{
    vkEndCommandBuffer(commandBuffer);

    VkCommandBufferSubmitInfo commandBufferSubmitInfo = {};
    commandBufferSubmitInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    commandBufferSubmitInfo.commandBuffer = commandBuffer;
    commandBufferSubmitInfo.deviceMask = 0u;

    VkSubmitInfo2 submitInfo = {};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submitInfo.commandBufferInfoCount = 1u;
    submitInfo.pCommandBufferInfos = &commandBufferSubmitInfo;
    
    vkQueueSubmit2(m_queue, 1u, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_queue);

    vkFreeCommandBuffers(m_device, m_commandPool, 1u, &commandBuffer);
}

void Renderer::CopyBuffer(const VkBuffer& srcBuffer, const VkBuffer& dstBuffer, VkDeviceSize size)
{
    VkBufferCopy2 copyRegion = {};
    copyRegion.sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2;
    copyRegion.size = size;

    VkCopyBufferInfo2 copyBufferInfo = {};
    copyBufferInfo.sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2;
    copyBufferInfo.srcBuffer = srcBuffer;
    copyBufferInfo.dstBuffer = dstBuffer;
    copyBufferInfo.regionCount = 1u;
    copyBufferInfo.pRegions = &copyRegion;

    VkCommandBuffer commandBuffer = BeginSingleTimeCommands();
    vkCmdCopyBuffer2(commandBuffer, &copyBufferInfo);
	EndSingleTimeCommands(commandBuffer);
}

void Renderer::CreateShaderStorageBuffers(GLFWwindow* window)
{
	std::default_random_engine randomEngine(static_cast<unsigned int>(time(nullptr)));
	std::uniform_real_distribution uniformDistribution(0.0f, 1.0f);

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);

	std::vector<Particle> particles(m_particleCount);    
	for (Particle& particle : particles)
	{
		const float radius = 0.25f * glm::sqrt(uniformDistribution(randomEngine));
		const float theta  = uniformDistribution(randomEngine) * 2.0f * glm::pi<float>();

		const float x = radius * glm::cos(theta) * height / width;
		const float y = radius * glm::sin(theta);

		particle.position = glm::vec2(x, y);
		particle.velocity = glm::normalize(glm::vec2(x, y)) * 0.00025f;
		particle.colour   = glm::vec4(uniformDistribution(randomEngine), uniformDistribution(randomEngine), uniformDistribution(randomEngine), 1.0f);
	}

	const VkDeviceSize bufferSize = sizeof(Particle) * m_particleCount;
    const VkBufferUsageFlags stagingBufferUsage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    const VkMemoryPropertyFlags stagingBufferMemoryProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	auto [stagingBuffer, stagingBufferMemory] = CreateBuffer(bufferSize, stagingBufferUsage, stagingBufferMemoryProperties);

    void* dataStaging = nullptr;
    vkMapMemory(m_device, stagingBufferMemory, 0ul, bufferSize, 0ul, &dataStaging);
    std::memcpy(dataStaging, particles.data(), static_cast<size_t>(bufferSize));
    vkUnmapMemory(m_device, stagingBufferMemory);

	m_shaderStorageBuffers.clear();
	m_shaderStorageBuffersMemory.clear();

	for (size_t i = 0ul; i < MAX_FRAMES_IN_FLIGHT; ++i)
	{
        const VkBufferUsageFlags storageBufferUsage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        const VkMemoryPropertyFlags storageBufferMemoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
		auto [storageBuffer, storageBufferMemory] = CreateBuffer(bufferSize, storageBufferUsage, storageBufferMemoryProperties);

		CopyBuffer(stagingBuffer, storageBuffer, bufferSize);

		m_shaderStorageBuffers.emplace_back(storageBuffer);
        m_shaderStorageBuffersMemory.emplace_back(storageBufferMemory);
	}

    vkDestroyBuffer(m_device, stagingBuffer, nullptr);
    vkFreeMemory(m_device, stagingBufferMemory, nullptr);
}

void Renderer::DestroyShaderStorageBuffers()
{
    for (VkBuffer& buffer : m_shaderStorageBuffers)
    {
        if (buffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(m_device, buffer, nullptr);
        }
    }
    m_shaderStorageBuffers.clear();

    for (VkDeviceMemory& memory : m_shaderStorageBuffersMemory)
    {
        if (memory != VK_NULL_HANDLE)
        {
            vkFreeMemory(m_device, memory, nullptr);
        }
    }
    m_shaderStorageBuffersMemory.clear();
}

void Renderer::CreateUniformBuffers()
{
    m_uniformBuffers.clear();
	m_uniformBuffersMemory.clear();
	m_uniformBuffersMapped.clear();

    VkDeviceSize bufferSize = sizeof(UniformBuffer);
    const VkBufferUsageFlags bufferUsage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    const VkMemoryPropertyFlags bufferMemoryProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	for (size_t i = 0ul; i < MAX_FRAMES_IN_FLIGHT; ++i)
	{
		auto [buffer, bufferMemory] = CreateBuffer(bufferSize, bufferUsage, bufferMemoryProperties);

		m_uniformBuffers.emplace_back(buffer);
		m_uniformBuffersMemory.emplace_back(bufferMemory);

        void* data = nullptr;
        vkMapMemory(m_device, bufferMemory, 0ul, bufferSize, 0ul, &data);
        m_uniformBuffersMapped.emplace_back(data);
	}
}

void Renderer::DestroyUniformBuffers()
{
    for (VkBuffer& uniformBuffer : m_uniformBuffers)
    {
        if (uniformBuffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(m_device, uniformBuffer, nullptr);
        }
    }
    m_uniformBuffers.clear();

    for (VkDeviceMemory& uniformBufferMemory : m_uniformBuffersMemory)
    {
        if (uniformBufferMemory != VK_NULL_HANDLE)
        {
            vkUnmapMemory(m_device, uniformBufferMemory);
            vkFreeMemory(m_device, uniformBufferMemory, nullptr);
        }
    }
    m_uniformBuffersMemory.clear();
    
    m_uniformBuffersMapped.clear();
}

void Renderer::UpdateUniformBuffer(uint32_t currentImage, double deltaTime)
{
	UniformBuffer ubo = {};
	ubo.deltaTime = static_cast<float>(deltaTime) * 2.0f;

	std::memcpy(m_uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void Renderer::CreateDescriptorPool()
{
    const std::array<VkDescriptorPoolSize, 2> descriptorPoolSizes = {
		VkDescriptorPoolSize{
            .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .descriptorCount = MAX_FRAMES_IN_FLIGHT,
        },
		VkDescriptorPoolSize{
            .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            .descriptorCount = MAX_FRAMES_IN_FLIGHT * 2,
        },
    };

	VkDescriptorPoolCreateInfo descriptorPoolCreateInfo = {};
    descriptorPoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	descriptorPoolCreateInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	descriptorPoolCreateInfo.maxSets = MAX_FRAMES_IN_FLIGHT;
	descriptorPoolCreateInfo.poolSizeCount = descriptorPoolSizes.size();
	descriptorPoolCreateInfo.pPoolSizes = descriptorPoolSizes.data();

    vkCreateDescriptorPool(m_device, &descriptorPoolCreateInfo, nullptr, &m_descriptorPool);
}

void Renderer::DestroyDescriptorPool()
{
    if (m_descriptorPool != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(m_device, m_descriptorPool, nullptr);
        m_descriptorPool = VK_NULL_HANDLE;
        m_computeDescriptorSets.clear();
    }
}

void Renderer::CreateComputeDescriptorSets()
{
    std::vector<VkDescriptorSetLayout> descriptorSetLayouts(MAX_FRAMES_IN_FLIGHT, m_computeDescriptorSetLayout);

	VkDescriptorSetAllocateInfo descriptorSetAllocateInfo = {};
    descriptorSetAllocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	descriptorSetAllocateInfo.descriptorPool = m_descriptorPool;
	descriptorSetAllocateInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
	descriptorSetAllocateInfo.pSetLayouts = descriptorSetLayouts.data();

    m_computeDescriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
    vkAllocateDescriptorSets(m_device, &descriptorSetAllocateInfo, m_computeDescriptorSets.data());

    for (size_t i = 0ul; i < MAX_FRAMES_IN_FLIGHT; ++i)
    {
        VkDescriptorBufferInfo descriptorBufferInfo = {};
        descriptorBufferInfo.buffer = m_uniformBuffers[i];
        descriptorBufferInfo.offset = 0ul;
        descriptorBufferInfo.range  = sizeof(UniformBuffer);

        size_t lastFrameIndex = (i + MAX_FRAMES_IN_FLIGHT - 1ul) % MAX_FRAMES_IN_FLIGHT;

        VkDescriptorBufferInfo storageBufferInfoLastFrame = {};
        storageBufferInfoLastFrame.buffer = m_shaderStorageBuffers[lastFrameIndex];
        storageBufferInfoLastFrame.offset = 0ul;
        storageBufferInfoLastFrame.range  = sizeof(Particle) * m_particleCount;

        VkDescriptorBufferInfo storageBufferInfoCurrentFrame = {};
        storageBufferInfoCurrentFrame.buffer = m_shaderStorageBuffers[i];
        storageBufferInfoCurrentFrame.offset = 0ul;
        storageBufferInfoCurrentFrame.range  = sizeof(Particle) * m_particleCount;

        const std::array<VkWriteDescriptorSet, 3ul> writeDescriptorSets = {
            VkWriteDescriptorSet{
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .pNext = nullptr,
                .dstSet = m_computeDescriptorSets[i],
                .dstBinding = 0u,
                .dstArrayElement = 0u,
                .descriptorCount = 1u,
                .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                .pImageInfo = nullptr,
                .pBufferInfo = &descriptorBufferInfo,
                .pTexelBufferView = nullptr,
            },
            VkWriteDescriptorSet{
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .pNext = nullptr,
                .dstSet = m_computeDescriptorSets[i],
                .dstBinding = 1u,
                .dstArrayElement = 0u,
                .descriptorCount = 1u,
                .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                .pImageInfo = nullptr,
                .pBufferInfo = &storageBufferInfoLastFrame,
                .pTexelBufferView = nullptr,
            },
            VkWriteDescriptorSet{
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .pNext = nullptr,
                .dstSet = m_computeDescriptorSets[i],
                .dstBinding = 2u,
                .dstArrayElement = 0u,
                .descriptorCount = 1u,
                .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                .pImageInfo = nullptr,
                .pBufferInfo = &storageBufferInfoCurrentFrame,
                .pTexelBufferView = nullptr,
            }
        };

        vkUpdateDescriptorSets(m_device, writeDescriptorSets.size(), writeDescriptorSets.data(), 0u, nullptr);
    }
}

void Renderer::DestroyComputeDescriptorSets()
{
    // EMPTY
}

void Renderer::CreateCommandBuffers()
{
	VkCommandBufferAllocateInfo commandBufferAllocateInfo = {};
    commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	commandBufferAllocateInfo.commandPool = m_commandPool;
	commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	commandBufferAllocateInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

    m_commandBuffers.resize(MAX_FRAMES_IN_FLIGHT);
    vkAllocateCommandBuffers(m_device, &commandBufferAllocateInfo, m_commandBuffers.data());
}

void Renderer::DestroyCommandBuffers()
{
    if (!m_commandBuffers.empty())
    {
        vkFreeCommandBuffers(m_device, m_commandPool, static_cast<uint32_t>(m_commandBuffers.size()), m_commandBuffers.data());
        m_commandBuffers.clear();
    }
}

void Renderer::CreateComputeCommandBuffers()
{
    VkCommandBufferAllocateInfo commandBufferAllocateInfo = {};
    commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	commandBufferAllocateInfo.commandPool = m_commandPool;
	commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	commandBufferAllocateInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

    m_computeCommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);
    vkAllocateCommandBuffers(m_device, &commandBufferAllocateInfo, m_computeCommandBuffers.data());
}

void Renderer::DestroyComputeCommandBuffers()
{
    if (!m_computeCommandBuffers.empty())
    {
        vkFreeCommandBuffers(m_device, m_commandPool, static_cast<uint32_t>(m_computeCommandBuffers.size()), m_computeCommandBuffers.data());
        m_computeCommandBuffers.clear();
    }
}

void Renderer::RecordCommandBuffer(uint32_t imageIndex)
{
	VkCommandBuffer& commandBuffer = m_commandBuffers[m_frameIndex];

    vkResetCommandBuffer(commandBuffer, 0);

    VkCommandBufferBeginInfo commandBufferBeginInfo = {};
    commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    vkBeginCommandBuffer(commandBuffer, &commandBufferBeginInfo);

	TransitionImageLayout(
	    imageIndex,
	    VK_IMAGE_LAYOUT_UNDEFINED,
	    VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
	    VK_ACCESS_2_NONE,
	    VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
	    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
	    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
	);

    VkClearValue clearColour = {};
    clearColour.color.float32[0] = 0.0f;
    clearColour.color.float32[1] = 0.0f;
    clearColour.color.float32[2] = 0.0f;
    clearColour.color.float32[3] = 1.0f;

    VkRenderingAttachmentInfo renderingAttachmentInfo = {};
    renderingAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    renderingAttachmentInfo.imageView = m_swapchainImageViews[imageIndex];
    renderingAttachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    renderingAttachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
    renderingAttachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    renderingAttachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    renderingAttachmentInfo.clearValue = clearColour;

    VkRenderingInfo renderingInfo = {};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = {0, 0};
    renderingInfo.renderArea.extent = m_swapchainExtent;
    renderingInfo.layerCount = 1u;
    renderingInfo.viewMask = 0u;
    renderingInfo.colorAttachmentCount = 1u;
    renderingInfo.pColorAttachments = &renderingAttachmentInfo;

    vkCmdBeginRendering(commandBuffer, &renderingInfo);
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_graphicsPipeline);

    VkViewport viewport = {};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(m_swapchainExtent.width);
    viewport.height = static_cast<float>(m_swapchainExtent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    vkCmdSetViewport(commandBuffer, 0u, 1u, &viewport);

    VkRect2D scissor = {};
    scissor.offset = {0, 0};
    scissor.extent = m_swapchainExtent;

    vkCmdSetScissor(commandBuffer, 0u, 1u, &scissor);

    const VkDeviceSize offset = 0ul;
    vkCmdBindVertexBuffers(commandBuffer, 0u, 1u, &m_shaderStorageBuffers[m_frameIndex], &offset);

    vkCmdDraw(commandBuffer, m_particleCount, 1u, 0u, 0u);

    vkCmdEndRendering(commandBuffer);

    TransitionImageLayout(
        imageIndex,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_2_NONE,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
    );

    vkEndCommandBuffer(commandBuffer);
}

void Renderer::TransitionImageLayout(
    uint32_t              imageIndex,
    VkImageLayout         oldLayout,
    VkImageLayout         newLayout,
    VkAccessFlags2        srcAccessMask,
    VkAccessFlags2        dstAccessMask,
    VkPipelineStageFlags2 srcStageMask,
    VkPipelineStageFlags2 dstStageMask)
{
	VkImageMemoryBarrier2 imageMemoryBarrier = {};
    imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
	imageMemoryBarrier.srcStageMask = srcStageMask;
	imageMemoryBarrier.srcAccessMask = srcAccessMask;
	imageMemoryBarrier.dstStageMask = dstStageMask;
	imageMemoryBarrier.dstAccessMask = dstAccessMask;
	imageMemoryBarrier.oldLayout = oldLayout;
	imageMemoryBarrier.newLayout = newLayout;
	imageMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	imageMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	imageMemoryBarrier.image = m_swapchainImages[imageIndex];
	imageMemoryBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	imageMemoryBarrier.subresourceRange.baseMipLevel = 0u;
	imageMemoryBarrier.subresourceRange.levelCount = 1u;
	imageMemoryBarrier.subresourceRange.baseArrayLayer = 0u;
	imageMemoryBarrier.subresourceRange.layerCount = 1u;

	VkDependencyInfo dependencyInfo = {};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
	dependencyInfo.imageMemoryBarrierCount = 1u;
	dependencyInfo.pImageMemoryBarriers = &imageMemoryBarrier;

    vkCmdPipelineBarrier2(m_commandBuffers[m_frameIndex], &dependencyInfo);
}

void Renderer::RecordComputeCommandBuffer()
{
    VkCommandBuffer commandBuffer = m_computeCommandBuffers[m_frameIndex];

    vkResetCommandBuffer(commandBuffer, 0);

    VkCommandBufferBeginInfo commandBufferBeginInfo = {};
    commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    vkBeginCommandBuffer(commandBuffer, &commandBufferBeginInfo);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computePipeline);

    VkDescriptorSet descriptorSet = m_computeDescriptorSets[m_frameIndex];
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_computePipelineLayout, 0u, 1u, &descriptorSet, 0u, nullptr);

    const uint32_t groupCountX = m_particleCount / 256u;
    vkCmdDispatch(commandBuffer, groupCountX, 1u, 1u);

    vkEndCommandBuffer(commandBuffer);
}

void Renderer::CreateSyncObjects()
{
    VkSemaphoreTypeCreateInfo timelineSemaphoreTypeCreateInfo = {};
    timelineSemaphoreTypeCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
    timelineSemaphoreTypeCreateInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    timelineSemaphoreTypeCreateInfo.initialValue = 0ul;

    VkSemaphoreCreateInfo timelineSemaphoreCreateInfo = {};
    timelineSemaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    timelineSemaphoreCreateInfo.pNext = &timelineSemaphoreTypeCreateInfo;

    vkCreateSemaphore(m_device, &timelineSemaphoreCreateInfo, nullptr, &m_computeTimelineSemaphore);
    m_timelineValue = 0ul;

    VkSemaphoreCreateInfo binarySemaphoreCreateInfo = {};
    binarySemaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceCreateInfo = {};
    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    m_imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    m_renderFinishedSemaphores.resize(m_swapchainImages.size());
    m_inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0ul; i < MAX_FRAMES_IN_FLIGHT; ++i)
    {
        vkCreateSemaphore(m_device, &binarySemaphoreCreateInfo, nullptr, &m_imageAvailableSemaphores[i]);
        vkCreateFence(m_device, &fenceCreateInfo, nullptr, &m_inFlightFences[i]);
    }
    for (size_t i = 0ul; i < m_swapchainImages.size(); ++i)
    {
        vkCreateSemaphore(m_device, &binarySemaphoreCreateInfo, nullptr, &m_renderFinishedSemaphores[i]);
    }
}

void Renderer::DestroySyncObjects()
{
    if (m_computeTimelineSemaphore != VK_NULL_HANDLE)
    {
        vkDestroySemaphore(m_device, m_computeTimelineSemaphore, nullptr);
        m_computeTimelineSemaphore = VK_NULL_HANDLE;
    }

    for (VkSemaphore& semaphore : m_imageAvailableSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE) 
        {
            vkDestroySemaphore(m_device, semaphore, nullptr);
        }
    }
    for (VkSemaphore& semaphore : m_renderFinishedSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE) 
        {
            vkDestroySemaphore(m_device, semaphore, nullptr);
        }
    }
    for (VkFence& fence : m_inFlightFences)
    {
        if (fence != VK_NULL_HANDLE) 
        {
            vkDestroyFence(m_device, fence, nullptr);
        }
    }

    m_imageAvailableSemaphores.clear();
    m_renderFinishedSemaphores.clear();
    m_inFlightFences.clear();
}

Renderer::Renderer(
    GLFWwindow* window, 
    const std::string& vertexShaderPath, 
    const std::string& fragmentShaderPath,
    const std::string& computeShaderPath,
	size_t particleCount) :
    m_particleCount(particleCount)
{
    CreateInstance();
#ifndef NDEBUG
    CreateDebugMessenger();
#endif
    CreateSurface(window);
    SelectPhysicalDevice();
    CreateDevice();
    CreateSwapchain(window);

    CreateGraphicsPipeline(vertexShaderPath, fragmentShaderPath);
    CreateComputeDescriptorSetLayout();
    CreateComputePipeline(computeShaderPath);

    CreateCommandPool();
    CreateShaderStorageBuffers(window);
    CreateUniformBuffers();

    CreateDescriptorPool();
    CreateComputeDescriptorSets();

    CreateCommandBuffers();
    CreateComputeCommandBuffers();
    
    CreateSyncObjects();
}

Renderer::~Renderer() noexcept
{
    vkDeviceWaitIdle(m_device);

    DestroySyncObjects();

    DestroyComputeCommandBuffers();
    DestroyCommandBuffers();
    
    DestroyComputeDescriptorSets();
    DestroyDescriptorPool();
    
    DestroyUniformBuffers();
    DestroyShaderStorageBuffers();
    DestroyCommandPool();

    DestroyComputePipeline();
    DestroyComputeDescriptorSetLayout();
    DestroyGraphicsPipeline();

    DestroySwapchain();
    DestroyDevice();
    DeselectPhysicalDevice();
    DestroySurface();
#ifndef NDEBUG
    DestroyDebugMessenger();
#endif
    DestroyInstance();
}

void Renderer::DrawFrame(GLFWwindow* window, double deltaTime)
{
    VkFence currentFence = m_inFlightFences[m_frameIndex];
    vkWaitForFences(m_device, 1u, &currentFence, VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0u;
    VkResult acquireResult = vkAcquireNextImageKHR(
        m_device, m_swapchain, UINT64_MAX, 
        m_imageAvailableSemaphores[m_frameIndex], 
        VK_NULL_HANDLE, &imageIndex
    );

    if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR)
    {
        RecreateSwapchain(window);
        return;
    }

    vkResetFences(m_device, 1u, &currentFence);

    UpdateUniformBuffer(m_frameIndex, deltaTime);

    {
        vkResetCommandBuffer(m_computeCommandBuffers[m_frameIndex], 0);
        RecordComputeCommandBuffer();

        m_timelineValue++;
        uint64_t computeWaitValue = m_timelineValue - 1; 
        uint64_t computeSignalValue = m_timelineValue;

        std::array<uint64_t, 2ul> waitValues = { 0ul, computeWaitValue };
        std::array<uint64_t, 1ul> signalValues = { computeSignalValue };

        VkTimelineSemaphoreSubmitInfo computeTimelineInfo = {};
        computeTimelineInfo.sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
        computeTimelineInfo.waitSemaphoreValueCount = static_cast<uint32_t>(waitValues.size());
        computeTimelineInfo.pWaitSemaphoreValues = waitValues.data();
        computeTimelineInfo.signalSemaphoreValueCount = static_cast<uint32_t>(signalValues.size());
        computeTimelineInfo.pSignalSemaphoreValues = signalValues.data();

        std::array<VkSemaphore, 2ul> computeWaitSemaphores = { 
            m_imageAvailableSemaphores[m_frameIndex], 
            m_computeTimelineSemaphore 
        };
        std::array<VkPipelineStageFlags, 2ul> computeWaitStages = { 
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT 
        };

        VkSubmitInfo computeSubmitInfo = {};
        computeSubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        computeSubmitInfo.pNext = &computeTimelineInfo;
        computeSubmitInfo.waitSemaphoreCount = static_cast<uint32_t>(computeWaitSemaphores.size());
        computeSubmitInfo.pWaitSemaphores = computeWaitSemaphores.data();
        computeSubmitInfo.pWaitDstStageMask = computeWaitStages.data();
        computeSubmitInfo.commandBufferCount = 1u;
        computeSubmitInfo.pCommandBuffers = &m_computeCommandBuffers[m_frameIndex];
        computeSubmitInfo.signalSemaphoreCount = 1u;
        computeSubmitInfo.pSignalSemaphores = &m_computeTimelineSemaphore;

        vkQueueSubmit(m_queue, 1u, &computeSubmitInfo, VK_NULL_HANDLE);
    }

    {
        vkResetCommandBuffer(m_commandBuffers[m_frameIndex], 0);
        RecordCommandBuffer(imageIndex);

        uint64_t graphicsWaitValue = m_timelineValue; 

        VkTimelineSemaphoreSubmitInfo graphicsTimelineInfo = {};
        graphicsTimelineInfo.sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
        graphicsTimelineInfo.waitSemaphoreValueCount = 1u;
        graphicsTimelineInfo.pWaitSemaphoreValues = &graphicsWaitValue;

        std::array<VkPipelineStageFlags, 1ul> graphicsWaitStages = { 
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT 
        };

        VkSubmitInfo graphicsSubmitInfo = {};
        graphicsSubmitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        graphicsSubmitInfo.pNext = &graphicsTimelineInfo;
        graphicsSubmitInfo.waitSemaphoreCount = 1u;
        graphicsSubmitInfo.pWaitSemaphores = &m_computeTimelineSemaphore;
        graphicsSubmitInfo.pWaitDstStageMask = graphicsWaitStages.data();
        graphicsSubmitInfo.commandBufferCount = 1u;
        graphicsSubmitInfo.pCommandBuffers = &m_commandBuffers[m_frameIndex];
        
        graphicsSubmitInfo.signalSemaphoreCount = 1u;
        graphicsSubmitInfo.pSignalSemaphores = &m_renderFinishedSemaphores[imageIndex];

        vkQueueSubmit(m_queue, 1u, &graphicsSubmitInfo, currentFence);

        VkPresentInfoKHR presentationInfo = {};
        presentationInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentationInfo.waitSemaphoreCount = 1u;
        presentationInfo.pWaitSemaphores = &m_renderFinishedSemaphores[imageIndex];
        presentationInfo.swapchainCount = 1u;
        presentationInfo.pSwapchains = &m_swapchain;
        presentationInfo.pImageIndices = &imageIndex;

        VkResult presentResult = vkQueuePresentKHR(m_queue, &presentationInfo);

        if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR || m_framebufferResized)
        {
            m_framebufferResized = false;
            RecreateSwapchain(window);
        }
        else if (presentResult != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to present swapchain image!");
        }
    }

    m_frameIndex = (m_frameIndex + 1ul) % MAX_FRAMES_IN_FLIGHT;
}

void Renderer::SetFramebufferResized() noexcept
{
    m_framebufferResized = true;
}

