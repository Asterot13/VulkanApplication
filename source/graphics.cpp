#include "graphics.h"
#include "precomp.h"
#include "GLFW/glfw3.h"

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
        gsl::span<gsl::czstring> suggestedExtensions = GetSuggestedExtensions();
        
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
    
    gsl::span<gsl::czstring> Graphics::GetSuggestedExtensions()
    {
        std::uint32_t glfwExtensionCount = 0;
        gsl::czstring* glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        return { glfwExtensions, glfwExtensionCount };
    }
}