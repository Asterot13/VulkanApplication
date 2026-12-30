#include "graphics.h"
#include "precomp.h"
#include <set>
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>
#include "utilities.h"
#include "glfw_window.h"
#include "stb_image.h"
#include "uniform_transformation.h"

#pragma region VK_FUNCTION_EXT_IMPL

VKAPI_ATTR VkResult VKAPI_CALL vkCreateDebugUtilsMessengerEXT(
    VkInstance instance,
    const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDebugUtilsMessengerEXT* pDebugMessenger)
{
    PFN_vkCreateDebugUtilsMessengerEXT function = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    
    if (function != nullptr)
    {
        return function(instance, pCreateInfo, pAllocator, pDebugMessenger);
    }
    else
    {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
};

VKAPI_ATTR void VKAPI_CALL vkDestroyDebugUtilsMessengerEXT(
    VkInstance instance,
    VkDebugUtilsMessengerEXT pDebugMessenger,
    const VkAllocationCallbacks* pAllocator)
{
    PFN_vkDestroyDebugUtilsMessengerEXT function = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    
    if (function != nullptr)
    {
        return function(instance, pDebugMessenger, pAllocator);
    }
};

#pragma endregion 

namespace veng
{
#pragma region VK_FUNCTION_EXT_IMPL
    static VKAPI_ATTR VkBool32 VKAPI_CALL ValidationCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT messageType,
        const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
        void* UserContext)
    {
        if (messageSeverity == VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        {
            spdlog::warn("Vulkan Validation {}", callbackData->pMessage);
        }
        else
        {
            spdlog::error("Vulkan Error {}", callbackData->pMessage);
        }
        
        return VK_FALSE; 
    }
    
    static VkDebugUtilsMessengerCreateInfoEXT GetCreateMessengerInfo()
    {
        VkDebugUtilsMessengerCreateInfoEXT createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | 
                                     VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | 
                                 VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        
        createInfo.pfnUserCallback = ValidationCallback;
        createInfo.pUserData = nullptr;
        
        return createInfo;
    }
#pragma endregion
    
#pragma region CLASS
    
    Graphics::Graphics(gsl::not_null<Window*> window)
        : window_(window)
    {
#ifndef NDEBUG
        validationEnabled_ = true;
#endif
        InitializeVulkan();
    }
    
    Graphics::~Graphics()
    {
        if (logicalDevice_ != VK_NULL_HANDLE)
        {
            vkDeviceWaitIdle(logicalDevice_);
            CleanupSwapChain();
            
            if (textureSampler != VK_NULL_HANDLE)
            {
                vkDestroySampler(logicalDevice_, textureSampler, nullptr);
            }
            
            if (texturePool != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorPool(logicalDevice_, texturePool, nullptr);
            }
            
            if (uniformPool != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorPool(logicalDevice_, uniformPool, nullptr);
            }
            
            if (textureSetLayout != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorSetLayout(logicalDevice_, textureSetLayout, nullptr);
            }
            
            if (uniformSetLayout != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorSetLayout(logicalDevice_, uniformSetLayout, nullptr);
            }

            for (Frame& frame : frames)
            {
                DestroyBuffer(frame.uniformBuffer);

                if (frame.stillRenderingFence != VK_NULL_HANDLE)
                {
                    vkDestroyFence(logicalDevice_, frame.stillRenderingFence, nullptr);
                }

                if (frame.imageAvailableSignal != VK_NULL_HANDLE)
                {
                    vkDestroySemaphore(logicalDevice_, frame.imageAvailableSignal, nullptr);
                }
            }
            
            if (commandPool != VK_NULL_HANDLE)
            {
                vkDestroyCommandPool(logicalDevice_, commandPool, nullptr);
            }
            
            if (pipelineLayout != VK_NULL_HANDLE)
            {
                vkDestroyPipelineLayout(logicalDevice_, pipelineLayout, nullptr);    
            }
            
            if (renderPass != VK_NULL_HANDLE)
            {
                vkDestroyRenderPass(logicalDevice_, renderPass, nullptr);
            }
            
            if (graphicsPipeline != VK_NULL_HANDLE)
            {
                vkDestroyPipeline(logicalDevice_, graphicsPipeline, nullptr);
            }
            
            vkDestroyDevice(logicalDevice_, nullptr);
        }
        
        if (instance_ != nullptr)
        {
            if (surface_ != VK_NULL_HANDLE)
            {
                vkDestroySurfaceKHR(instance_, surface_, nullptr);
            }
            if (debugMessenger_ != VK_NULL_HANDLE)
            {
                vkDestroyDebugUtilsMessengerEXT(instance_, debugMessenger_, nullptr);
            }
            vkDestroyInstance(instance_, nullptr);
        }
    }

    void Graphics::InitializeVulkan()
    {
        CreateInstance();
        SetupDebugMessenger();
        CreateSurface();
        PickPhysicalDevice();
        CreateLogicalDeviceAndQueues();
        CreateSwapChain();
        CreateImageViews();
        CreateRenderPass();
        CreateDescriptorSetLayouts();
        CreateGraphicsPipeline();
        CreateDepthResources();
        CreateFramebuffers();
        CreateCommandPool();
        CreateCommandBuffers();
        CreateSignals();
        CreateUniformBuffers();
        CreateDescriptorPools();
        CreateDescriptorSets();
        CreateTextureSampler();
    }

    void Graphics::CreateInstance()
    {
        std::array<gsl::czstring, 1> validationLayers = { "VK_LAYER_KHRONOS_validation" };
        if (!AreAllLayersSupported(validationLayers))
        {
            validationEnabled_ = false;
        }
        
        std::vector<gsl::czstring> requiredExtensions = GetRequiredInstanceExtensions();
        
        VkApplicationInfo appInfo = {};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pNext = nullptr;
        appInfo.pApplicationName = "Vulkan Application";
        appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.pEngineName = "Vulkan Engine";
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.apiVersion = VK_API_VERSION_1_0;
        
        VkInstanceCreateInfo instanceInfo = {};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceInfo.pNext = nullptr;
        instanceInfo.pApplicationInfo = &appInfo;
        instanceInfo.enabledExtensionCount = requiredExtensions.size();
        instanceInfo.ppEnabledExtensionNames = requiredExtensions.data();
        
        VkDebugUtilsMessengerCreateInfoEXT messenger_create_info = GetCreateMessengerInfo();
        if (validationEnabled_)
        {
            instanceInfo.pNext = &messenger_create_info;
            instanceInfo.enabledLayerCount = validationLayers.size();
            instanceInfo.ppEnabledLayerNames = validationLayers.data();
        }
        else
        {
            instanceInfo.enabledLayerCount = 0;
            instanceInfo.ppEnabledLayerNames = nullptr;
        }
        
        VkResult result = vkCreateInstance(&instanceInfo, nullptr, &instance_);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Cannot create instance!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    void Graphics::CreateDescriptorSetLayouts()
    {
        // Uniform
        VkDescriptorSetLayoutBinding uniformLayoutBinding = {};
        uniformLayoutBinding.binding = 0;
        uniformLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        uniformLayoutBinding.descriptorCount = 1;
        uniformLayoutBinding.stageFlags = VK_SHADER_STAGE_ALL_GRAPHICS;
        
        VkDescriptorSetLayoutCreateInfo uniformLayoutCreateInfo = {};
        uniformLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        uniformLayoutCreateInfo.bindingCount = 1;
        uniformLayoutCreateInfo.pBindings = &uniformLayoutBinding;
        
        VkResult createUniformDescriptorSetLayoutResult = vkCreateDescriptorSetLayout(logicalDevice_, &uniformLayoutCreateInfo, nullptr, &uniformSetLayout);
        if (createUniformDescriptorSetLayoutResult != VK_SUCCESS)
        {
            spdlog::error("Cannot create uniform descriptor set layout!");
            std::exit(EXIT_FAILURE);
        }
        
        // Texture
        VkDescriptorSetLayoutBinding textureLayoutBinding = {};
        textureLayoutBinding.binding = 0;
        textureLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        textureLayoutBinding.descriptorCount = 1;
        textureLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        
        VkDescriptorSetLayoutCreateInfo textureLayoutCreateInfo = {};
        textureLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        textureLayoutCreateInfo.bindingCount = 1;
        textureLayoutCreateInfo.pBindings = &textureLayoutBinding;
        
        VkResult createTextureDescriptorSetLayoutResult = vkCreateDescriptorSetLayout(logicalDevice_, &textureLayoutCreateInfo, nullptr, &textureSetLayout);
        if (createTextureDescriptorSetLayoutResult != VK_SUCCESS)
        {
            spdlog::error("Cannot create texture descriptor set layout!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    void Graphics::CreateDescriptorPools()
    {
        // Uniform
        VkDescriptorPoolSize uniformPoolSize = {};
        uniformPoolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        uniformPoolSize.descriptorCount = MAX_BUFFERED_FRAMES;
        
        VkDescriptorPoolCreateInfo uniformPoolCreateInfo = {};
        uniformPoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        uniformPoolCreateInfo.poolSizeCount = 1;
        uniformPoolCreateInfo.pPoolSizes = &uniformPoolSize;
        uniformPoolCreateInfo.maxSets = MAX_BUFFERED_FRAMES;
        
        VkResult createUniformPoolResult = vkCreateDescriptorPool(logicalDevice_, &uniformPoolCreateInfo, nullptr, &uniformPool);
        if (createUniformPoolResult != VK_SUCCESS)
        {
            spdlog::error("Cannot create uniform pool!");
            std::exit(EXIT_FAILURE);
        }
        
        // Texture
        VkPhysicalDeviceProperties properties = {};
        vkGetPhysicalDeviceProperties(physicalDevice_, &properties);
        
        VkDescriptorPoolSize texturePoolSize = {};
        texturePoolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        texturePoolSize.descriptorCount = properties.limits.maxDescriptorSetSamplers;
        
        VkDescriptorPoolCreateInfo texturePoolCreateInfo = {};
        texturePoolCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        texturePoolCreateInfo.poolSizeCount = 1;
        texturePoolCreateInfo.pPoolSizes = &texturePoolSize;
        texturePoolCreateInfo.maxSets = properties.limits.maxDescriptorSetSamplers;
        texturePoolCreateInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        
        VkResult createTexturePoolResult = vkCreateDescriptorPool(logicalDevice_, &texturePoolCreateInfo, nullptr, &texturePool);
        if (createTexturePoolResult != VK_SUCCESS)
        {
            spdlog::error("Cannot create texture pool!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    void Graphics::CreateDescriptorSets()
    {
        for (Frame& frame : frames)
        {
            VkDescriptorSetAllocateInfo descriptorSetAllocateInfo = {};
            descriptorSetAllocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            descriptorSetAllocateInfo.descriptorPool = uniformPool;
            descriptorSetAllocateInfo.descriptorSetCount = 1;
            descriptorSetAllocateInfo.pSetLayouts = &uniformSetLayout;

            VkResult result = vkAllocateDescriptorSets(logicalDevice_, &descriptorSetAllocateInfo, &frame.uniformSet);
            if (result != VK_SUCCESS)
            {
                spdlog::error("Cannot create descriptor set!");
                std::exit(EXIT_FAILURE);
            }

            VkDescriptorBufferInfo bufferInfo = {};
            bufferInfo.buffer = frame.uniformBuffer.buffer;
            bufferInfo.offset = 0;
            bufferInfo.range = sizeof(UniformTransformations);

            VkWriteDescriptorSet writeDescriptorSet = {};
            writeDescriptorSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writeDescriptorSet.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            writeDescriptorSet.dstSet = frame.uniformSet;
            writeDescriptorSet.dstBinding = 0;
            writeDescriptorSet.dstArrayElement = 0;
            writeDescriptorSet.descriptorCount = 1;
            writeDescriptorSet.pBufferInfo = &bufferInfo;

            vkUpdateDescriptorSets(logicalDevice_, 1, &writeDescriptorSet, 0, nullptr);
        }
    }

    void Graphics::SetupDebugMessenger()
    {
        if (!validationEnabled_)
        {
            return;
        }
        
        VkDebugUtilsMessengerCreateInfoEXT messenger_info = GetCreateMessengerInfo();
        VkResult result = vkCreateDebugUtilsMessengerEXT(instance_, &messenger_info, nullptr, &debugMessenger_);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Cannot create debug messenger!");
            return;
        }
    }

    void Graphics::CreateDepthResources()
    {
        VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;
        depthTexture = CreateImage({extent.width, extent.height}, depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        depthTexture.image_view = CreateImageView(depthTexture.image, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
    }
    
#pragma endregion 

#pragma region VK_EXTENTIONS
    gsl::span<gsl::czstring> Graphics::GetSuggestedInstanceExtensions()
    {
        std::uint32_t glfwExtensionCount = 0;
        gsl::czstring* glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        return { glfwExtensions, glfwExtensionCount };
    }

    std::vector<gsl::czstring> Graphics::GetRequiredInstanceExtensions()
    {
        gsl::span<gsl::czstring> suggestedExtensions = GetSuggestedInstanceExtensions();
        std::vector<gsl::czstring> requiredExtensions(suggestedExtensions.size());
        std::copy(suggestedExtensions.begin(), suggestedExtensions.end(), requiredExtensions.begin());
        
        if (validationEnabled_)
        {
            requiredExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }
        
        if (!AreAllExtensionsSupported(requiredExtensions))
        {
            std::exit(EXIT_FAILURE);
        }
        
        return requiredExtensions;
    }

    std::vector<VkExtensionProperties> Graphics::GetSupportedInstanceExtensions()
    {
        std::uint32_t count;
        vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
        
        if (count == 0)
        {
            return {};
        }
        
        std::vector<VkExtensionProperties> properties(count);
        vkEnumerateInstanceExtensionProperties(nullptr, &count, properties.data());
        return properties;
    }
    
    bool ExtensionMatchesName(gsl::czstring name, const VkExtensionProperties& properties)
    {
        return veng::streq(properties.extensionName, name);
    }
    
    bool IsExtensionSupported(gsl::span<VkExtensionProperties> extensions, gsl::czstring name)
    {
        return std::any_of(
            extensions.begin(), extensions.end(),
            std::bind_front(ExtensionMatchesName, name));
    }

    bool Graphics::AreAllExtensionsSupported(gsl::span<gsl::czstring> extensions)
    {
        std::vector<VkExtensionProperties> supportedExtensions = GetSupportedInstanceExtensions();
        return std::all_of(extensions.begin(), extensions.end(), std::bind_front(IsExtensionSupported, supportedExtensions));
    }
#pragma endregion 

#pragma region VK_LAYERS
    std::vector<VkLayerProperties> Graphics::GetSupportedValidationLayers()
    {
        std::uint32_t count;
        vkEnumerateInstanceLayerProperties(&count, nullptr);
        
        if (count == 0)
        {
            return {};
        }
        
        std::vector<VkLayerProperties> properties(count);
        vkEnumerateInstanceLayerProperties(&count, properties.data());
        return properties;
    }
    
    bool LayerMatchesName(gsl::czstring name, const VkLayerProperties& properties)
    {
        return veng::streq(properties.layerName, name);
    }
    
    bool IsLayerSupported(gsl::span<VkLayerProperties> layers, gsl::czstring name)
    {
        return std::ranges::any_of(layers.begin(), layers.end(), std::bind_front(LayerMatchesName, name));
    }

    bool Graphics::AreAllLayersSupported(gsl::span<gsl::czstring> layers)
    {
        std::vector<VkLayerProperties> supportedLayers = GetSupportedValidationLayers();
        return std::all_of(layers.begin(), layers.end(), std::bind_front(IsLayerSupported, supportedLayers));
    }
#pragma endregion

#pragma region DEVICED_AND_QUEUES
    
    std::vector<VkExtensionProperties> Graphics::GetDeviceAvailableExtensions(VkPhysicalDevice device)
    {
        uint32_t availableExtensionCount = 0;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &availableExtensionCount, nullptr);
        std::vector<VkExtensionProperties> availableExtensions(availableExtensionCount);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &availableExtensionCount, availableExtensions.data());
        return availableExtensions;
    }
    
    bool Graphics::AreAllDeviceExtensionsSupported(VkPhysicalDevice device)
    {
        std::vector<VkExtensionProperties> AvailableExtensions = GetDeviceAvailableExtensions(device);
        return std::all_of(requiredDeviceExtensions_.begin(), requiredDeviceExtensions_.end(), std::bind_front(IsExtensionSupported, AvailableExtensions));
    }
    
    bool Graphics::IsDeviceSuitable(VkPhysicalDevice device)
    {
        QueueFamilyIndices families = FindQueueFamilies(device);

        VkPhysicalDeviceFeatures supportedFeatures = {};
        vkGetPhysicalDeviceFeatures(device, &supportedFeatures);

        return families.IsValid()
            && AreAllDeviceExtensionsSupported(device)
            && GetSwapChainProperties(device).IsValid()
            && supportedFeatures.depthBounds
            && supportedFeatures.depthClamp;
    }

    Graphics::QueueFamilyIndices Graphics::FindQueueFamilies(VkPhysicalDevice device)
    {
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());
        
        auto graphicsFamilyIt = std::find_if(queueFamilies.begin(), queueFamilies.end(), [](const VkQueueFamilyProperties& prop)
            {
               return prop.queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_TRANSFER_BIT); 
            });
        
        QueueFamilyIndices result;
        result.graphicsFamily =  graphicsFamilyIt - queueFamilies.begin();
        
        for (uint32_t i = 0; i < queueFamilies.size(); i++)
        {
            VkBool32 hasPresentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface_, &hasPresentSupport);
            if (hasPresentSupport)
            {
                result.presentFamily = i;
                break;
            }
        }
        
        return result;
    }

    void Graphics::PickPhysicalDevice()
    {
        std::vector<VkPhysicalDevice> devices = GetAvailablePhysicalDevices();
        std::erase_if(devices, std::not_fn(std::bind_front(&Graphics::IsDeviceSuitable, this)));
        
        // score and order them ... you can peak GPUs rather than CPUs
        physicalDevice_ = devices[0];
        
        for (VkPhysicalDevice device : devices)
        {
            VkPhysicalDeviceProperties deviceProperties;
            vkGetPhysicalDeviceProperties(device, &deviceProperties);
            spdlog::info("Physical device is {}", deviceProperties.deviceName);
        }
    }
    
    std::vector<VkPhysicalDevice> Graphics::GetAvailablePhysicalDevices()
    {
        std::uint32_t device_count;
        vkEnumeratePhysicalDevices(instance_, &device_count, nullptr);
        
        if (device_count == 0)
        {
            return {};
        }
        
        std::vector<VkPhysicalDevice> devices(device_count);
        vkEnumeratePhysicalDevices(instance_, &device_count, devices.data());
        
        return devices;
    }
    
    void Graphics::CreateLogicalDeviceAndQueues()
    {
        QueueFamilyIndices families = FindQueueFamilies(physicalDevice_);
        
        if (!families.IsValid())
        {
            spdlog::error("Physical device is empty!");
            std::exit(EXIT_FAILURE);
        }
        
        std::set<std::uint32_t> queueFamilies = { families.graphicsFamily.value(), families.presentFamily.value() };
        std::float_t queuePriority = 1.0f;
        
        std::vector<VkDeviceQueueCreateInfo> deviceQueueCreateInfos;
        for (std::uint32_t queueFamily : queueFamilies)
        {
            VkDeviceQueueCreateInfo queueInfo = {};
            queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueInfo.queueFamilyIndex = queueFamily;
            queueInfo.queueCount = 1;
            queueInfo.pQueuePriorities = &queuePriority;
            deviceQueueCreateInfos.push_back(queueInfo);
        }

        // you can set necessary features
        VkPhysicalDeviceFeatures requiredPhysicalFeatures = {};
        requiredPhysicalFeatures.depthBounds = true;
        requiredPhysicalFeatures.depthClamp = true;
        
        VkDeviceCreateInfo deviceInfo = {};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = deviceQueueCreateInfos.size();
        deviceInfo.pQueueCreateInfos = deviceQueueCreateInfos.data();
        deviceInfo.pEnabledFeatures = &requiredPhysicalFeatures;
        deviceInfo.enabledExtensionCount = requiredDeviceExtensions_.size();
        deviceInfo.ppEnabledExtensionNames = requiredDeviceExtensions_.data();
        deviceInfo.enabledLayerCount = 0; // deprecated
        
        VkResult result = vkCreateDevice(physicalDevice_, &deviceInfo, nullptr, &logicalDevice_);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create logical device!");
            std::exit(EXIT_FAILURE);
        }
        
        vkGetDeviceQueue(logicalDevice_, families.graphicsFamily.value(), 0, &graphicsQueue_);
        vkGetDeviceQueue(logicalDevice_, families.presentFamily.value(), 0, &presentQueue_);
    }
#pragma endregion
    
#pragma region PRESENTATION
    void Graphics::CreateSurface()
    {
        VkResult result = glfwCreateWindowSurface(instance_, window_->GetHandle(), nullptr, &surface_);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create window surface!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    Graphics::SwapChainProperties Graphics::GetSwapChainProperties(VkPhysicalDevice device) const
    {
        SwapChainProperties properties;
        
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface_, &properties.surfaceCapabilities);
        
        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface_, &formatCount, nullptr);
        properties.surfaceFormats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface_, &formatCount, properties.surfaceFormats.data());
        
        uint32_t presentModesCount;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface_, &presentModesCount, nullptr);
        properties.presentModes.resize(presentModesCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface_, &presentModesCount, properties.presentModes.data());
        
        return properties;
    }
    
    bool IsRgbaTypeFormat(const VkSurfaceFormatKHR& format_properties)
    {
        return format_properties.format == VK_FORMAT_R8G8B8A8_SRGB ||
            format_properties.format == VK_FORMAT_B8G8R8A8_SRGB;
    }
    
    bool IsSrgbColorSpace(const VkSurfaceFormatKHR& format_properties)
    {
        return format_properties.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    }
    
    bool IsCorrectFormat(const VkSurfaceFormatKHR& format_properties)
    {
        return IsRgbaTypeFormat(format_properties) && IsSrgbColorSpace(format_properties);
    }
    
    VkSurfaceFormatKHR Graphics::ChooseSwapSurfaceFormat(gsl::span<VkSurfaceFormatKHR> availableFormats)
    {
        if (availableFormats.size() == 1 && availableFormats[0].format == VK_FORMAT_UNDEFINED)
        {
            return { VK_FORMAT_R8G8B8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
        }
        
        auto it = std::ranges::find_if(availableFormats, IsCorrectFormat);
        if (it != availableFormats.end())
        {
            return *it;
        }
        
        return availableFormats[0];
    }
    
    bool IsMailboxPresentMode(const VkPresentModeKHR& mode)
    {
        return mode == VK_PRESENT_MODE_MAILBOX_KHR;
    }
    
    VkPresentModeKHR Graphics::ChooseSwapPresentMode(gsl::span<VkPresentModeKHR> availablePresentModes)
    {
        if (std::ranges::any_of(availablePresentModes, IsMailboxPresentMode))
        {
            return VK_PRESENT_MODE_MAILBOX_KHR;
        }
        
        return VK_PRESENT_MODE_FIFO_KHR;
    }
    
    VkExtent2D Graphics::ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities)
    {
        constexpr uint32_t kInvalidSize = std::numeric_limits<uint32_t>::max();
        VkExtent2D actualExtent;
        if (capabilities.currentExtent.width != kInvalidSize)
        {
            return capabilities.currentExtent;
        }
        else
        {
            glm::ivec2 size = window_->GetFramebufferSize();
            actualExtent = 
            {
                static_cast<uint32_t>(size.x),
                static_cast<uint32_t>(size.y)
            };
        }
        
        actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
        return actualExtent;
    }
    
    uint32_t Graphics::ChooseSwapImageCount(const VkSurfaceCapabilitiesKHR& capabilities)
    {
        uint32_t actualImageCount = capabilities.minImageCount + 1;
        if (capabilities.maxImageCount > 0 && capabilities.maxImageCount < actualImageCount)
        {
            actualImageCount = capabilities.maxImageCount;
        }
        
        return actualImageCount;
    }
    
    void Graphics::CreateSwapChain()
    {
        SwapChainProperties properties = GetSwapChainProperties(physicalDevice_);
        
        surfaceFormat = ChooseSwapSurfaceFormat(properties.surfaceFormats);
        presentMode = ChooseSwapPresentMode(properties.presentModes);
        extent = ChooseSwapExtent(properties.surfaceCapabilities);
        uint32_t image_count = ChooseSwapImageCount(properties.surfaceCapabilities);
        
        VkSwapchainCreateInfoKHR swapChainCreateInfo = {};
        swapChainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapChainCreateInfo.surface = surface_;
        swapChainCreateInfo.minImageCount = image_count;
        swapChainCreateInfo.imageFormat = surfaceFormat.format;
        swapChainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;
        swapChainCreateInfo.imageExtent = extent;
        swapChainCreateInfo.imageArrayLayers = 1;
        swapChainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        swapChainCreateInfo.presentMode = presentMode;
        swapChainCreateInfo.preTransform = properties.surfaceCapabilities.currentTransform;
        swapChainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        swapChainCreateInfo.clipped = VK_TRUE;
        swapChainCreateInfo.oldSwapchain = VK_NULL_HANDLE;
        
        QueueFamilyIndices indices = FindQueueFamilies(physicalDevice_);
        
        if (indices.graphicsFamily.value() != indices.presentFamily.value())
        {
            std::array<uint32_t, 2> familyIndices[] = 
            {
                indices.graphicsFamily.value(),
                indices.presentFamily.value()
            };
            
            swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            swapChainCreateInfo.queueFamilyIndexCount = familyIndices->size();
            swapChainCreateInfo.pQueueFamilyIndices = familyIndices->data();
        }
        else
        {
            swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }
        
        VkResult result = vkCreateSwapchainKHR(logicalDevice_, &swapChainCreateInfo, nullptr, &swapChain_);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create swap chain!");
            std::exit(EXIT_FAILURE);
        }
        
        std::uint32_t actualImageCount;
        vkGetSwapchainImagesKHR(logicalDevice_, swapChain_, &actualImageCount, nullptr);
        swapChainImages_.resize(actualImageCount);
        vkGetSwapchainImagesKHR(logicalDevice_, swapChain_, &actualImageCount, swapChainImages_.data());

        // A frame fence does not cover the presentation queue's semaphore wait.
        VkSemaphoreCreateInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        renderFinishedSignals_.resize(actualImageCount);
        for (VkSemaphore& signal : renderFinishedSignals_)
        {
            if (vkCreateSemaphore(logicalDevice_, &info, nullptr, &signal) != VK_SUCCESS)
            {
                spdlog::error("Failed to create render-finished semaphore!");
                std::exit(EXIT_FAILURE);
            }
        }
    }
    
    VkImageView Graphics::CreateImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlag)
    {
        VkImageViewCreateInfo imageViewCreateInfo = {};
        imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        imageViewCreateInfo.image = image;
        imageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        imageViewCreateInfo.format = format;
        imageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.subresourceRange.aspectMask = aspectFlag;
        imageViewCreateInfo.subresourceRange.baseMipLevel = 0;
        imageViewCreateInfo.subresourceRange.levelCount = 1;
        imageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
        imageViewCreateInfo.subresourceRange.layerCount = 1;
        
        VkImageView view;
        VkResult result = vkCreateImageView(logicalDevice_, &imageViewCreateInfo, nullptr, &view);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create image view!");
            std::exit(EXIT_FAILURE);
        }
        
        return view;
    }
    
    void Graphics::CreateImageViews()
    {
        swapChainImageViews_.resize(swapChainImages_.size());
        auto imageViewIt = swapChainImageViews_.begin();
        
        for (VkImage image : swapChainImages_)
        {
            *imageViewIt = CreateImageView(image, surfaceFormat.format, VK_IMAGE_ASPECT_COLOR_BIT);
            ++imageViewIt;
        }
    }
    
    void Graphics::RecreateSwapChain()
    {
        glm::ivec2 size = window_->GetFramebufferSize();
        while (size.x == 0 || size.y == 0)
        {
            size = window_->GetFramebufferSize();
            glfwWaitEvents();
        }
        
        vkDeviceWaitIdle(logicalDevice_);
        CleanupSwapChain();
        
        CreateSwapChain();
        CreateImageViews();
        CreateDepthResources();
        CreateFramebuffers();
    }
    
    void Graphics::CleanupSwapChain()
    {
        if (logicalDevice_ == VK_NULL_HANDLE)
        {
            return;
        }
        
        for (VkFramebuffer frameBuffer : swapChainFramebuffers_)
        {
            vkDestroyFramebuffer(logicalDevice_, frameBuffer, nullptr);
        }
        
        DestroyTexture(depthTexture);
        for (VkSemaphore signal : renderFinishedSignals_)
        {
            vkDestroySemaphore(logicalDevice_, signal, nullptr);
        }
        renderFinishedSignals_.clear();

        for (VkImageView view : swapChainImageViews_)
        {
            vkDestroyImageView(logicalDevice_, view, nullptr);
        }
        
        if (swapChain_ != VK_NULL_HANDLE)
        {
            vkDestroySwapchainKHR(logicalDevice_, swapChain_, nullptr);
        }
    }
#pragma endregion
    
#pragma region GRAPHICS_PIPELINE
    
    VkShaderModule Graphics::CreateShaderModule(gsl::span<uint8_t> buffer)
    {
        if (buffer.empty())
        {
            return VK_NULL_HANDLE;
        }
        
        VkShaderModuleCreateInfo shaderModuleCreateInfo = {};
        shaderModuleCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderModuleCreateInfo.codeSize = buffer.size();
        shaderModuleCreateInfo.pCode = reinterpret_cast<uint32_t*>(buffer.data());
        
        VkShaderModule shaderModule;
        VkResult result = vkCreateShaderModule(logicalDevice_, &shaderModuleCreateInfo, nullptr, &shaderModule);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create shader module!");
            return VK_NULL_HANDLE;
        }
        
        return shaderModule;
    }
    
    void Graphics::CreateRenderPass()
    {
        VkAttachmentDescription colorAttachmentDescription = {};
        colorAttachmentDescription.format = surfaceFormat.format;
        colorAttachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
        colorAttachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colorAttachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachmentDescription.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        
        VkAttachmentReference colorAttachmentReference = {};
        colorAttachmentReference.attachment = 0;
        colorAttachmentReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkAttachmentDescription depthAttachmentDescription = {};
        depthAttachmentDescription.format = VK_FORMAT_D32_SFLOAT;
        depthAttachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
        depthAttachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depthAttachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depthAttachmentDescription.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkAttachmentReference depthAttachmentReference = {};
        depthAttachmentReference.attachment = 1;
        depthAttachmentReference.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        
        VkSubpassDescription mainSubpass = {};
        mainSubpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        mainSubpass.colorAttachmentCount = 1;
        mainSubpass.pColorAttachments = &colorAttachmentReference;
        mainSubpass.pDepthStencilAttachment = &depthAttachmentReference;

        VkSubpassDependency dependency = {};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        // All frames share the depth attachment, including late depth writes.
        dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                                  VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        std::array<VkAttachmentDescription, 2> attachments = { colorAttachmentDescription, depthAttachmentDescription };
        
        VkRenderPassCreateInfo renderPassInfo = {};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderPassInfo.attachmentCount = attachments.size();
        renderPassInfo.pAttachments = attachments.data();
        renderPassInfo.subpassCount = 1;
        renderPassInfo.pSubpasses = &mainSubpass;
        renderPassInfo.dependencyCount = 1;
        renderPassInfo.pDependencies = &dependency;
        
        VkResult result = vkCreateRenderPass(logicalDevice_, &renderPassInfo, nullptr, &renderPass);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create render pass!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    void Graphics::CreateGraphicsPipeline()
    {
        std::vector<uint8_t> basicVertexData = ReadFile("./basic.vert.spv");
        VkShaderModule vertexShader = CreateShaderModule(basicVertexData);
        gsl::final_action destroyVertexShader([this, &vertexShader] { vkDestroyShaderModule(logicalDevice_, vertexShader, nullptr); });
        
        std::vector<uint8_t> basicFragmentData = ReadFile("./basic.frag.spv");
        VkShaderModule fragmentShader = CreateShaderModule(basicFragmentData);
        gsl::final_action destroyFragmentShader([this, &fragmentShader] { vkDestroyShaderModule(logicalDevice_, fragmentShader, nullptr); });
        
        if (vertexShader == VK_NULL_HANDLE || fragmentShader == VK_NULL_HANDLE)
        {
            spdlog::error("Failed to create vertex or fragment shader!");
            std::exit(EXIT_FAILURE);
        }
        
        VkPipelineShaderStageCreateInfo vertexShaderStageCreateInfo = {};
        vertexShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertexShaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertexShaderStageCreateInfo.module = vertexShader;
        vertexShaderStageCreateInfo.pName = "main";
        
        VkPipelineShaderStageCreateInfo fragmentShaderStageCreateInfo = {};
        fragmentShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragmentShaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragmentShaderStageCreateInfo.module = fragmentShader;
        fragmentShaderStageCreateInfo.pName = "main";
        
        std::array<VkPipelineShaderStageCreateInfo, 2> stageInfos[] = { vertexShaderStageCreateInfo, fragmentShaderStageCreateInfo };
        std::array<VkDynamicState, 2> dynamicStates = 
        {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };
        
        VkPipelineDynamicStateCreateInfo dynamicStateInfo = {};
        dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicStateInfo.dynamicStateCount = dynamicStates.size();
        dynamicStateInfo.pDynamicStates = dynamicStates.data();
        
        VkViewport viewport = GetViewport();
        
        VkRect2D scissor = GetScissor();
        
        VkPipelineViewportStateCreateInfo viewportInfo = {};
        viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportInfo.viewportCount = 1;
        viewportInfo.pViewports = &viewport;
        viewportInfo.scissorCount = 1;
        viewportInfo.pScissors = &scissor;
        
        auto vertexBindingDescription = Vertex::GetBindingDescription();
        auto vertexAttributeDescriptions = Vertex::GetAttributeDescriptions();
        
        VkPipelineVertexInputStateCreateInfo vertexInputInfo = {};
        vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInputInfo.vertexBindingDescriptionCount = 1;
        vertexInputInfo.pVertexBindingDescriptions = &vertexBindingDescription;
        vertexInputInfo.vertexAttributeDescriptionCount = vertexAttributeDescriptions.size();
        vertexInputInfo.pVertexAttributeDescriptions = vertexAttributeDescriptions.data();
        
        VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo = {};
        inputAssemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssemblyInfo.primitiveRestartEnable = VK_FALSE;
        
        VkPipelineRasterizationStateCreateInfo rasterizationInfo = {};
        rasterizationInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizationInfo.depthClampEnable = VK_FALSE;
        rasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
        rasterizationInfo.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizationInfo.lineWidth = 1.0f;
        rasterizationInfo.cullMode = VK_CULL_MODE_NONE;
        rasterizationInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rasterizationInfo.depthBiasEnable = VK_FALSE;
        
        VkPipelineMultisampleStateCreateInfo multisampleInfo = {};
        multisampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampleInfo.sampleShadingEnable = VK_FALSE;
        multisampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        
        VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
        colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colorBlendAttachment.blendEnable = VK_TRUE;
        colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
        
        VkPipelineColorBlendStateCreateInfo colorBlendState = {};
        colorBlendState.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlendState.logicOpEnable = VK_FALSE;
        colorBlendState.attachmentCount = 1;
        colorBlendState.pAttachments = &colorBlendAttachment;

        VkPipelineDepthStencilStateCreateInfo depthStencilInfo = {};
        depthStencilInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencilInfo.depthTestEnable = VK_TRUE;
        depthStencilInfo.depthWriteEnable = VK_TRUE;
        depthStencilInfo.depthCompareOp = VK_COMPARE_OP_LESS;
        depthStencilInfo.depthBoundsTestEnable = VK_TRUE;
        depthStencilInfo.minDepthBounds = 0.0f;
        depthStencilInfo.maxDepthBounds = 1.0f;
        depthStencilInfo.stencilTestEnable = VK_FALSE;
        
        VkPipelineLayoutCreateInfo layoutInfo = {};
        layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        
        VkPushConstantRange modelMatrixRange = {};
        modelMatrixRange.offset = 0;
        modelMatrixRange.size = sizeof(glm::mat4);
        modelMatrixRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        
        std::array<VkDescriptorSetLayout, 2> descriptorSetLayouts = { uniformSetLayout, textureSetLayout };
        layoutInfo.pushConstantRangeCount = 1;
        layoutInfo.pPushConstantRanges = &modelMatrixRange;
        layoutInfo.setLayoutCount = descriptorSetLayouts.size();
        layoutInfo.pSetLayouts = descriptorSetLayouts.data();
        
        VkResult layoutResult = vkCreatePipelineLayout(logicalDevice_, &layoutInfo, nullptr, &pipelineLayout);
        
        if (layoutResult != VK_SUCCESS)
        {
            spdlog::error("Failed to create pipeline layout!");
            std::exit(EXIT_FAILURE);
        }
        
        VkGraphicsPipelineCreateInfo pipelineCreateInfo = {};
        pipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineCreateInfo.stageCount = stageInfos->size();
        pipelineCreateInfo.pStages = stageInfos->data();
        pipelineCreateInfo.pVertexInputState = &vertexInputInfo;
        pipelineCreateInfo.pInputAssemblyState = &inputAssemblyInfo;
        pipelineCreateInfo.pViewportState = &viewportInfo;
        pipelineCreateInfo.pRasterizationState = &rasterizationInfo;
        pipelineCreateInfo.pMultisampleState = &multisampleInfo;
        pipelineCreateInfo.pDepthStencilState = &depthStencilInfo;
        pipelineCreateInfo.pColorBlendState = &colorBlendState;
        pipelineCreateInfo.pDynamicState = &dynamicStateInfo;
        pipelineCreateInfo.layout = pipelineLayout;
        pipelineCreateInfo.renderPass = renderPass;
        pipelineCreateInfo.subpass = 0;
        
        VkResult pipelineResult = vkCreateGraphicsPipelines(logicalDevice_, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &graphicsPipeline);
        if (pipelineResult != VK_SUCCESS)
        {
            spdlog::error("Failed to create graphics pipeline!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    VkViewport Graphics::GetViewport()
    {
        VkViewport viewport = {};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float_t>(extent.width);
        viewport.height = static_cast<float_t>(extent.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        return viewport;
    }
    
    VkRect2D Graphics::GetScissor()
    {
        VkRect2D scissor = {};
        scissor.offset = { 0, 0 };
        scissor.extent = extent;
        return scissor;
    }
#pragma endregion
  
#pragma region DRAWING
    bool Graphics::BeginFrame()
    {
        if (vkWaitForFences(logicalDevice_, 1, &frames[currentFrame].stillRenderingFence, VK_TRUE, UINT64_MAX) != VK_SUCCESS)
        {
            throw std::runtime_error("Failed to wait for frame fence!");
        }
        
        VkResult acquireNextImageResult = vkAcquireNextImageKHR(logicalDevice_, swapChain_, UINT64_MAX, frames[currentFrame].imageAvailableSignal, VK_NULL_HANDLE, &currentImageIndex);
        if (acquireNextImageResult == VK_ERROR_OUT_OF_DATE_KHR)
        {
            // we need to recreate swapchain and linked resources
            RecreateSwapChain();
            return false;
        }
        
        if (acquireNextImageResult == VK_TIMEOUT || acquireNextImageResult == VK_NOT_READY)
        {
            return false;
        }
        
        if (acquireNextImageResult != VK_SUCCESS && acquireNextImageResult != VK_SUBOPTIMAL_KHR)
        {
            spdlog::error("Failed to acquire swapchain image!");
            throw std::runtime_error("Failed to acquire swapchain image!");
        }
        
        VkResult resetFenceResult = vkResetFences(logicalDevice_, 1, &frames[currentFrame].stillRenderingFence);
        if (resetFenceResult != VK_SUCCESS)
        {
            spdlog::error("Failed to reset fence!");
            throw std::runtime_error("Failed to reset fence!");
        }
        BeginCommands();
        SetModelMatrix(glm::mat4(1.0f));
        return true;
    }
    
    void Graphics::SetModelMatrix(glm::mat4 modelMatrix)
    {
        vkCmdPushConstants(frames[currentFrame].commandBuffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(glm::mat4), &modelMatrix);
    }
    
    void Graphics::SetViewProjection(glm::mat4 view, glm::mat4 Projection)
    {
        UniformTransformations transformations(view, Projection);
        std::memcpy(frames[currentFrame].uniformBufferLocation, &transformations, sizeof(transformations));
    }
    
    void Graphics::CreateFramebuffers()
    {
        swapChainFramebuffers_.resize(swapChainImageViews_.size());
        
        for (uint32_t i = 0; i < swapChainImageViews_.size(); i++)
        {
            std::array<VkImageView, 2> attachments = { swapChainImageViews_[i], depthTexture.image_view };

            VkFramebufferCreateInfo framebufferInfo = {};
            framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            framebufferInfo.renderPass = renderPass;
            framebufferInfo.attachmentCount = attachments.size();
            framebufferInfo.pAttachments = attachments.data();
            framebufferInfo.width = extent.width;
            framebufferInfo.height = extent.height;
            framebufferInfo.layers = 1;
            
            VkResult createFrameBufferRes = vkCreateFramebuffer(logicalDevice_, &framebufferInfo, nullptr, &swapChainFramebuffers_[i]);
            if (createFrameBufferRes != VK_SUCCESS)
            {
                spdlog::error("Failed to create swap chain framebuffer {}!", i);
                std::exit(EXIT_FAILURE);
            }
        }
    }
    
    void Graphics::CreateCommandPool()
    {
        QueueFamilyIndices queueFamilyIndices = FindQueueFamilies(physicalDevice_);
        
        VkCommandPoolCreateInfo poolInfo = {};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();
        
        VkResult result = vkCreateCommandPool(logicalDevice_, &poolInfo, nullptr, &commandPool);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create command pool!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    void Graphics::CreateCommandBuffers()
    {
        VkCommandBufferAllocateInfo commandBufferAllocateInfo = {};
        commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        commandBufferAllocateInfo.commandPool = commandPool;
        commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commandBufferAllocateInfo.commandBufferCount = 1;

        for (Frame& frame : frames)
        {
            VkResult result = vkAllocateCommandBuffers(logicalDevice_, &commandBufferAllocateInfo, &frame.commandBuffer);
            if (result != VK_SUCCESS)
            {
                spdlog::error("Failed to create command buffers!");
                std::exit(EXIT_FAILURE);
            }
        }
    }
    
    void Graphics::BeginCommands()
    {
        vkResetCommandBuffer(frames[currentFrame].commandBuffer, 0);
        
        VkCommandBufferBeginInfo beginInfo = {};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        
        VkResult beginResult = vkBeginCommandBuffer(frames[currentFrame].commandBuffer, &beginInfo);
        if (beginResult != VK_SUCCESS)
        {
            spdlog::error("Failed to begin command buffer!");
            throw std::runtime_error("Failed to begin command buffer!");
        }
        
        VkRenderPassBeginInfo renderPassBeginInfo = {};
        renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassBeginInfo.renderPass = renderPass;
        renderPassBeginInfo.framebuffer = swapChainFramebuffers_[currentImageIndex];
        renderPassBeginInfo.renderArea.offset = { 0, 0 };
        renderPassBeginInfo.renderArea.extent = extent;
        
        std::array<VkClearValue, 2> clearValues{};
        clearValues[0].color = {{ 0.0f, 0.0f, 0.0f, 1.0f } };
        clearValues[1].depthStencil = {1.0f, 0};

        renderPassBeginInfo.clearValueCount = clearValues.size();
        renderPassBeginInfo.pClearValues = clearValues.data();
        
        vkCmdBeginRenderPass(frames[currentFrame].commandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
        
        vkCmdBindPipeline(frames[currentFrame].commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, graphicsPipeline);
        VkViewport viewport = GetViewport();
        VkRect2D scissor = GetScissor();
        
        vkCmdSetViewport(frames[currentFrame].commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(frames[currentFrame].commandBuffer, 0, 1, &scissor);
    }
    
    void Graphics::EndCommands()
    {
        vkCmdEndRenderPass(frames[currentFrame].commandBuffer);
        VkResult result = vkEndCommandBuffer(frames[currentFrame].commandBuffer);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to end command buffer!");
            throw std::runtime_error("Failed to end command buffer!");
        }
    }
    
    void Graphics::RenderBuffer(BufferHandle handle, uint32_t vertexCount)
    {
        VkDeviceSize offset = 0;
        vkCmdBindDescriptorSets(frames[currentFrame].commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &frames[currentFrame].uniformSet, 0, nullptr);
        vkCmdBindVertexBuffers(frames[currentFrame].commandBuffer, 0, 1, &handle.buffer, &offset);
        vkCmdDraw(frames[currentFrame].commandBuffer, vertexCount, 1, 0, 0);
    }

    void Graphics::RenderIndexedBuffer(BufferHandle vertexBuffer, BufferHandle indexBuffer, uint32_t indexCount)
    {
        VkDeviceSize offset = 0;
        vkCmdBindDescriptorSets(frames[currentFrame].commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &frames[currentFrame].uniformSet, 0, nullptr);
        vkCmdBindVertexBuffers(frames[currentFrame].commandBuffer, 0, 1, &vertexBuffer.buffer, &offset);
        vkCmdBindIndexBuffer(frames[currentFrame].commandBuffer, indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(frames[currentFrame].commandBuffer, indexCount, 1, 0, 0, 0);
    }
    
    void Graphics::CreateSignals()
    {
        for (Frame& frame : frames)
        {
            VkSemaphoreCreateInfo createSemaphoreInfo = {};
            createSemaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

            if (vkCreateSemaphore(logicalDevice_, &createSemaphoreInfo, nullptr, &frame.imageAvailableSignal) != VK_SUCCESS)
            {
                spdlog::error("Failed to create imageAvailableSignal!");
                std::exit(EXIT_FAILURE);
            }

            VkFenceCreateInfo fenceCreateInfo = {};
            fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

            if (vkCreateFence(logicalDevice_, &fenceCreateInfo, nullptr, &frame.stillRenderingFence) != VK_SUCCESS)
            {
                spdlog::error("Failed to create stillRenderingFence!");
                std::exit(EXIT_FAILURE);
            }
        }
    }
    
    void Graphics::EndFrame()
    {
        EndCommands();

        VkPipelineStageFlags stageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        
        VkSubmitInfo submitInfo = {};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &frames[currentFrame].imageAvailableSignal;
        submitInfo.pWaitDstStageMask = &stageMask;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &frames[currentFrame].commandBuffer;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &renderFinishedSignals_[currentImageIndex];
        
        VkResult queueSubmitResult = vkQueueSubmit(graphicsQueue_, 1, &submitInfo, frames[currentFrame].stillRenderingFence);
        if (queueSubmitResult != VK_SUCCESS)
        {
            spdlog::error("Failed to submit command buffer!");
            throw std::runtime_error("Failed to submit command buffer!");
        }
        
        VkPresentInfoKHR presentInfo = {};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &renderFinishedSignals_[currentImageIndex];
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &swapChain_;
        presentInfo.pImageIndices = &currentImageIndex;

        VkResult queuePresentResult = vkQueuePresentKHR(presentQueue_, &presentInfo);
        if (queuePresentResult == VK_ERROR_OUT_OF_DATE_KHR || queuePresentResult == VK_SUBOPTIMAL_KHR)
        {
            RecreateSwapChain();
        }
        else if (queuePresentResult != VK_SUCCESS)
        {
            spdlog::error("Failed to present swapchain!");
            throw std::runtime_error("Failed to present swapchain!");
        }

        currentFrame = (currentFrame + 1) % MAX_BUFFERED_FRAMES;
    }
#pragma endregion 
    
#pragma region BUFFERS
    
    uint32_t Graphics::FindMemoryType(uint32_t typeBitFilter, VkMemoryPropertyFlags requiredProperties)
    {
        VkPhysicalDeviceMemoryProperties memoryProperties;
        vkGetPhysicalDeviceMemoryProperties(physicalDevice_, &memoryProperties);
        gsl::span<VkMemoryType> memoryTypes(memoryProperties.memoryTypes, memoryProperties.memoryTypeCount);
        
        for (uint32_t i = 0; i < memoryTypes.size(); i++)
        {
            bool passesFilter = typeBitFilter & (1 << i);
            bool hasMemoryFlags = (memoryTypes[i].propertyFlags & requiredProperties) == requiredProperties;
            
            if (passesFilter && hasMemoryFlags)
            {
                return i;
            }
        }
        
        throw std::runtime_error("Failed to find memory types!");
    }
    
    BufferHandle Graphics::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
    {
        BufferHandle handle = {};
        
        VkBufferCreateInfo bufferCreateInfo = {};
        bufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferCreateInfo.size = size;
        bufferCreateInfo.usage = usage;
        bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        
        VkResult createBufferResult = vkCreateBuffer(logicalDevice_, &bufferCreateInfo, nullptr, &handle.buffer);
        if (createBufferResult != VK_SUCCESS)
        {
            spdlog::error("Failed to create vertex buffer!");
            throw std::runtime_error("Failed to create vertex buffer!");
        }
        
        VkMemoryRequirements memoryRequirements;
        vkGetBufferMemoryRequirements(logicalDevice_, handle.buffer, &memoryRequirements);
        
        uint32_t choosenMemoryType = FindMemoryType(memoryRequirements.memoryTypeBits, properties);
        
        VkMemoryAllocateInfo memoryAllocateInfo = {};
        memoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        memoryAllocateInfo.allocationSize = memoryRequirements.size;
        memoryAllocateInfo.memoryTypeIndex = choosenMemoryType;
        
        VkResult memoryAllocationResult = vkAllocateMemory(logicalDevice_, &memoryAllocateInfo, nullptr, &handle.memory);
        if (memoryAllocationResult != VK_SUCCESS)
        {
            spdlog::error("Failed to allocate memory!");
            throw std::runtime_error("Failed to allocate memory!");
        }
        
        VkResult bindBufferResult = vkBindBufferMemory(logicalDevice_, handle.buffer, handle.memory, 0);
        if (bindBufferResult != VK_SUCCESS)
        {
            spdlog::error("Failed to bind buffer!");
            DestroyBuffer(handle);
            throw std::runtime_error("Failed to bind buffer!");
        }
        
        return handle;
    }
    
    BufferHandle Graphics::CreateVertexBuffer(gsl::span<Vertex> vertices)
    {
        VkDeviceSize size = sizeof(Vertex) * vertices.size();
        BufferHandle stagingHandle = CreateBuffer(size, 
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        
        void* data;
        VkResult mapResult = vkMapMemory(logicalDevice_, stagingHandle.memory, 0, size, 0, &data);
        if (mapResult != VK_SUCCESS)
        {
            spdlog::error("Failed to map memory!");
            DestroyBuffer(stagingHandle);
            throw std::runtime_error("Failed to map vertex buffer!");
        }
        std::memcpy(data, vertices.data(), size);
        vkUnmapMemory(logicalDevice_, stagingHandle.memory);
        
        BufferHandle gpuHandle = CreateBuffer(size, 
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, 
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        
        VkCommandBuffer transientCommands = BeginTransientCommandBuffer();
        VkBufferCopy copyInfo = {};
        copyInfo.srcOffset = 0;
        copyInfo.dstOffset = 0;
        copyInfo.size = size;
        
        vkCmdCopyBuffer(transientCommands, stagingHandle.buffer, gpuHandle.buffer, 1, &copyInfo);
        
        EndTransientCommandBuffer(transientCommands);
        DestroyBuffer(stagingHandle);
        
        return gpuHandle;
    }
    
    BufferHandle Graphics::CreateIndexBuffer(gsl::span<uint32_t> indices)
    {
        VkDeviceSize size = sizeof(uint32_t) * indices.size();
        BufferHandle stagingHandle = CreateBuffer(size, 
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT, 
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        
        void* data;
        VkResult mapResult = vkMapMemory(logicalDevice_, stagingHandle.memory, 0, size, 0, &data);
        if (mapResult != VK_SUCCESS)
        {
            spdlog::error("Failed to map memory!");
            DestroyBuffer(stagingHandle);
            throw std::runtime_error("Failed to map vertex buffer!");
        }
        std::memcpy(data, indices.data(), size);
        vkUnmapMemory(logicalDevice_, stagingHandle.memory);
        
        BufferHandle gpuHandle = CreateBuffer(size, 
            VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, 
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        
        VkCommandBuffer transientCommands = BeginTransientCommandBuffer();
        VkBufferCopy copyInfo = {};
        copyInfo.srcOffset = 0;
        copyInfo.dstOffset = 0;
        copyInfo.size = size;
        
        vkCmdCopyBuffer(transientCommands, stagingHandle.buffer, gpuHandle.buffer, 1, &copyInfo);
        
        EndTransientCommandBuffer(transientCommands);
        DestroyBuffer(stagingHandle);
        
        return gpuHandle;
    }
    
    void Graphics::DestroyBuffer(BufferHandle handle)
    {
        vkDeviceWaitIdle(logicalDevice_);
        vkDestroyBuffer(logicalDevice_, handle.buffer, nullptr);
        vkFreeMemory(logicalDevice_, handle.memory, nullptr);
    }
    
    VkCommandBuffer Graphics::BeginTransientCommandBuffer()
    {
        VkCommandBufferAllocateInfo allocateInfo = {};
        allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocateInfo.commandPool = commandPool;
        allocateInfo.commandBufferCount = 1;
        
        VkCommandBuffer buffer;
        VkResult allocateInfoResult = vkAllocateCommandBuffers(logicalDevice_, &allocateInfo, &buffer);
        if (allocateInfoResult != VK_SUCCESS)
        {
            spdlog::error("Failed to allocate command buffers!");
            throw std::runtime_error("Failed to allocate command buffers!");
        }
        
        VkCommandBufferBeginInfo commandBufferBeginInfo = {};
        commandBufferBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        commandBufferBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        
        VkResult beginInfoResult = vkBeginCommandBuffer(buffer, &commandBufferBeginInfo);
        if (beginInfoResult != VK_SUCCESS)
        {
            spdlog::error("Failed to begin command buffer!");
            throw std::runtime_error("Failed to begin command buffer!");
        }
        
        return buffer;
    }
    
    void Graphics::EndTransientCommandBuffer(VkCommandBuffer buffer)
    {
        vkEndCommandBuffer(buffer);
        
        VkSubmitInfo submitInfo = {};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &buffer;
        
        VkResult submitResult = vkQueueSubmit(graphicsQueue_, 1, &submitInfo, VK_NULL_HANDLE);
        if (submitResult != VK_SUCCESS)
        {
            spdlog::error("Failed to submit command buffer!");
            throw std::runtime_error("Failed to submit command buffer!");
        }
        
        vkQueueWaitIdle(graphicsQueue_);
        vkFreeCommandBuffers(logicalDevice_, commandPool, 1, &buffer);
    }
    
    void Graphics::CreateUniformBuffers()
    {
        VkDeviceSize bufferSize = sizeof(UniformTransformations);
        for (Frame& frame : frames)
        {
            frame.uniformBuffer = CreateBuffer(bufferSize,
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

            VkResult mapResult = vkMapMemory(logicalDevice_, frame.uniformBuffer.memory, 0, bufferSize, 0, &frame.uniformBufferLocation);
            if (mapResult != VK_SUCCESS)
            {
                spdlog::error("Failed to map uniform buffer!");
                throw std::runtime_error("Failed to map uniform buffer!");
            }
        }
    }
#pragma endregion 
    
#pragma region TEXTURE
    
    void Graphics::CreateTextureSampler()
    {
        VkSamplerCreateInfo samplerInfo = {};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_FALSE;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.mipLodBias = 0.0f;
        samplerInfo.minLod = 0.0f;
        samplerInfo.maxLod = 0.0f;
        samplerInfo.maxAnisotropy = 1.0f;
        
        VkResult samplerCreateResult = vkCreateSampler(logicalDevice_, &samplerInfo, nullptr, &textureSampler);
        if (samplerCreateResult != VK_SUCCESS)
        {
            spdlog::error("Failed to create texture sampler!");
            std::exit(EXIT_FAILURE);
        }
    }
    
    TextureHandle Graphics::CreateTexture(gsl::czstring path)
    {
        glm::ivec2 imageExtents;
        int32_t channels;
        std::vector<uint8_t> imageFileData = ReadFile(path);
        stbi_uc* pixelData = stbi_load_from_memory(imageFileData.data(), imageFileData.size(), &imageExtents.x, &imageExtents.y, &channels, STBI_rgb_alpha);
        
        VkDeviceSize bufferSize = imageExtents.x * imageExtents.y * 4;
        BufferHandle stagingBuffer = CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        
        void* data_location;
        VkResult mapMemoryResult = vkMapMemory(logicalDevice_, stagingBuffer.memory, 0, bufferSize, 0, &data_location);
        if (mapMemoryResult != VK_SUCCESS)
        {
            spdlog::error("Failed to map staging buffer!");
            throw std::runtime_error("Failed to map staging buffer!");
        }
        
        std::memcpy(data_location, pixelData, bufferSize);
        vkUnmapMemory(logicalDevice_, stagingBuffer.memory);
        
        stbi_image_free(pixelData);
        
        TextureHandle handle = CreateImage(imageExtents, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        TransitionImageLayout(handle.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        CopyBufferToImage(stagingBuffer.buffer, handle.image, imageExtents);
        TransitionImageLayout(handle.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        
        handle.image_view = CreateImageView(handle.image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT);
        
        VkDescriptorSetAllocateInfo descriptorSetAllocateInfo = {};
        descriptorSetAllocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        descriptorSetAllocateInfo.descriptorPool = texturePool;
        descriptorSetAllocateInfo.descriptorSetCount = 1;
        descriptorSetAllocateInfo.pSetLayouts = &textureSetLayout;
        
        VkResult result = vkAllocateDescriptorSets(logicalDevice_, &descriptorSetAllocateInfo, &handle.set);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Cannot create handle descriptor set!");
            std::exit(EXIT_FAILURE);
        }
        
        VkDescriptorImageInfo imageInfo = {};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = handle.image_view;
        imageInfo.sampler = textureSampler;
        
        VkWriteDescriptorSet descriptorWrite = {};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = handle.set;
        descriptorWrite.dstBinding = 0;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        descriptorWrite.descriptorCount = 1;
        descriptorWrite.pImageInfo = &imageInfo;
        
        vkUpdateDescriptorSets(logicalDevice_, 1, &descriptorWrite, 0, nullptr);
        
        DestroyBuffer(stagingBuffer);
        return handle;
    }
    
    TextureHandle Graphics::CreateImage(glm::ivec2 size, VkFormat imageFormat, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties)
    {
        TextureHandle handle = {};
        
        VkImageCreateInfo imageCreateInfo = {};
        imageCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageCreateInfo.usage = usage;
        imageCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        imageCreateInfo.imageType = VK_IMAGE_TYPE_2D;
        imageCreateInfo.extent.width = size.x;
        imageCreateInfo.extent.height = size.y;
        imageCreateInfo.extent.depth = 1;
        imageCreateInfo.mipLevels = 1;
        imageCreateInfo.arrayLayers = 1;
        imageCreateInfo.format = imageFormat;
        imageCreateInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageCreateInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageCreateInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageCreateInfo.flags = 0;
        
        VkResult createBufferResult = vkCreateImage(logicalDevice_, &imageCreateInfo, nullptr, &handle.image);
        if (createBufferResult != VK_SUCCESS)
        {
            spdlog::error("Failed to create vertex buffer!");
            throw std::runtime_error("Failed to create vertex buffer!");
        }
        
        VkMemoryRequirements memoryRequirements;
        vkGetImageMemoryRequirements(logicalDevice_, handle.image, &memoryRequirements);
        
        uint32_t choosenMemoryType = FindMemoryType(memoryRequirements.memoryTypeBits, properties);
        
        VkMemoryAllocateInfo memoryAllocateInfo = {};
        memoryAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        memoryAllocateInfo.allocationSize = memoryRequirements.size;
        memoryAllocateInfo.memoryTypeIndex = choosenMemoryType;
        
        VkResult memoryAllocationResult = vkAllocateMemory(logicalDevice_, &memoryAllocateInfo, nullptr, &handle.memory);
        if (memoryAllocationResult != VK_SUCCESS)
        {
            spdlog::error("Failed to allocate memory!");
            DestroyTexture(handle);
            throw std::runtime_error("Failed to allocate memory!");
        }
        
        VkResult bindImageResult = vkBindImageMemory(logicalDevice_, handle.image, handle.memory, 0);
        if (bindImageResult != VK_SUCCESS)
        {
            spdlog::error("Failed to bind buffer!");
            DestroyTexture(handle);
            throw std::runtime_error("Failed to bind buffer!");
        }
        
        return handle;
    }
    
    void Graphics::TransitionImageLayout(VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout)
    {
        VkCommandBuffer localCommandBuffer = BeginTransientCommandBuffer();
        
        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = oldLayout;
        barrier.newLayout = newLayout;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.subresourceRange.levelCount = 1;
        
        VkPipelineStageFlags sourceStage;
        VkPipelineStageFlags destinationStage;
        
        if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        }
        else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        {
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
            destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        }
        else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
        {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            destinationStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        }

        if (newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
        {
            barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        }
        else
        {
            barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        }
        
        vkCmdPipelineBarrier(localCommandBuffer, sourceStage, destinationStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
        
        EndTransientCommandBuffer(localCommandBuffer);
    }
    
    void Graphics::CopyBufferToImage(VkBuffer buffer, VkImage image, glm::ivec2 imageSize)
    {
        VkCommandBuffer localCommandBuffer = BeginTransientCommandBuffer();
        
        VkBufferImageCopy region = {};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;
        region.imageOffset = { 0, 0, 0 };
        region.imageExtent = { static_cast<uint32_t>(imageSize.x), static_cast<uint32_t>(imageSize.y), 1 };
        
        vkCmdCopyBufferToImage(localCommandBuffer, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        
        EndTransientCommandBuffer(localCommandBuffer);
    }
    
    void Graphics::DestroyTexture(TextureHandle handle)
    {
        vkDeviceWaitIdle(logicalDevice_);
        vkFreeDescriptorSets(logicalDevice_, texturePool, 1, &handle.set);
        vkDestroyImageView(logicalDevice_, handle.image_view, nullptr);
        vkDestroyImage(logicalDevice_, handle.image, nullptr);
        vkFreeMemory(logicalDevice_, handle.memory, nullptr);
    }
    
    void Graphics::SetTexture(TextureHandle handle)
    {
        vkCmdBindDescriptorSets(frames[currentFrame].commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 1, 1, &handle.set, 0, nullptr);
    }
    
#pragma endregion
}
