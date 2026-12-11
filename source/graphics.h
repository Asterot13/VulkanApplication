#pragma once
#include <vulkan/vulkan.h>

namespace veng
{
    class Window;
    class Graphics final
    {
    
    struct QueueFamilyIndices
    {
        std::optional<uint32_t> graphicsFamily = std::nullopt;
        std::optional<uint32_t> presentFamily = std::nullopt;
        
        bool IsValid() const { return graphicsFamily.has_value() /*&& presentFamily.has_value()*/; }
        
    };
    
    public:
        Graphics(gsl::not_null<Window*> window);
        ~Graphics();
        
    private:
        
        void InitializeVulkan();
        void CreateInstance();
        void SetupDebugMessenger();
        void CreateLogicalDeviceAndQueues();
        std::vector<gsl::czstring> GetRequiredInstanceExtensions();
        
        static gsl::span<gsl::czstring> GetSuggestedInstanceExtensions();
        static std::vector<VkExtensionProperties> GetSupportedInstanceExtensions();
        static bool AreAllExtensionsSupported(gsl::span<gsl::czstring> extensions);
        
        static std::vector<VkLayerProperties> GetSupportedValidationLayers();
        static bool AreAllLayersSupported(gsl::span<gsl::czstring> layers);
        
        void PickPhysicalDevice();
        std::vector<VkPhysicalDevice> GetAvailablePhysicalDevices();
        bool IsDeviceSuitable(VkPhysicalDevice device);
        QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device);
        
        VkInstance instance_ = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT debugMessenger_ = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
        VkDevice logicalDevice_ = VK_NULL_HANDLE;
        VkQueue graphicsQueue_ = VK_NULL_HANDLE;
        gsl::not_null<Window*> window_;
        bool validationEnabled_ = false;
    };
}
