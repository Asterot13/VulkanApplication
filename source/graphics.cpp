#include "graphics.h"
#include "precomp.h"
#include "utilities.h"
#include "glfw_window.h"
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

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
        createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        
        createInfo.pfnUserCallback = ValidationCallback;
        createInfo.pUserData = nullptr;
        
        return createInfo;
    }
    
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
        if (logicalDevice_ != nullptr)
        {
            vkDestroyDevice(logicalDevice_, nullptr);
        }
        
        if (instance_ != nullptr)
        {
            if (debugMessenger_ != nullptr)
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
        PickPhysicalDevice();
        CreateLogicalDeviceAndQueues();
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
            std::exit(EXIT_FAILURE);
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

#pragma region DEVICED_AND_QUEUES
    
    bool Graphics::IsDeviceSuitable(VkPhysicalDevice device)
    {
        QueueFamilyIndices families = FindQueueFamilies(device);
        return families.IsValid();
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
        result.graphicsFamily = graphicsFamilyIt - queueFamilies.begin();
        return result;
    }

    void Graphics::PickPhysicalDevice()
    {
        std::vector<VkPhysicalDevice> devices = GetAvailablePhysicalDevices();
        std::erase_if(devices, std::not_fn(std::bind_front(&Graphics::IsDeviceSuitable, this)));
        
        // score and order them ... you can peak GPUs rather than CPUs
        physicalDevice_ = devices[0];
        
        for (VkPhysicalDevice& device : devices)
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
        
        std::float_t queuePriority = 1.0f;
        
        VkDeviceQueueCreateInfo queueInfo = {};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = families.graphicsFamily.value();
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &queuePriority;
        
        VkPhysicalDeviceFeatures requiredPhysicalFeatures = {};
        // you can set necessary features
        
        VkDeviceCreateInfo deviceInfo = {};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;
        deviceInfo.pEnabledFeatures = &requiredPhysicalFeatures;
        deviceInfo.enabledExtensionCount = 0;
        deviceInfo.enabledLayerCount = 0; // deprecated
        
        VkResult result = vkCreateDevice(physicalDevice_, &deviceInfo, nullptr, &logicalDevice_);
        if (result != VK_SUCCESS)
        {
            spdlog::error("Failed to create logical device!");
            std::exit(EXIT_FAILURE);
        }
        
        vkGetDeviceQueue(logicalDevice_, queueInfo.queueFamilyIndex, 0, &graphicsQueue_);
    }
#pragma endregion
}
