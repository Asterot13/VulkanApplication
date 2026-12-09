#include "graphics.h"
#include "precomp.h"
#include "utilities.h"
#include "GLFW/glfw3.h"
#include "glfw_window.h"

namespace veng
{
    Graphics::Graphics(gsl::not_null<Window*> window)
        : window_(window)
    {
        InitializeVulkan();
    }
    
    Graphics::~Graphics()
    {
        if (instance_ != nullptr)
        {
            vkDestroyInstance(instance_, nullptr);
        }
    }

    void Graphics::InitializeVulkan()
    {
        CreateInstance();
    }

    void Graphics::CreateInstance()
    {
        gsl::span<gsl::czstring> suggestedExtensions = GetSuggestedInstanceExtensions();
        if (!AreAllExtensionsSupported(suggestedExtensions))
        {
            std::exit(EXIT_FAILURE);
        }
        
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
        instanceInfo.enabledExtensionCount = suggestedExtensions.size();
        instanceInfo.ppEnabledExtensionNames = suggestedExtensions.data();
        instanceInfo.enabledLayerCount = 0;
        
        VkResult result = vkCreateInstance(&instanceInfo, nullptr, &instance_);
        if (result != VK_SUCCESS)
        {
            std::exit(EXIT_FAILURE);
        }
    }
    
    gsl::span<gsl::czstring> Graphics::GetSuggestedInstanceExtensions()
    {
        std::uint32_t glfwExtensionCount = 0;
        gsl::czstring* glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        return { glfwExtensions, glfwExtensionCount };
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
}