#pragma once
#include <vulkan/vulkan.h>

namespace veng
{
    class Window;
    class Graphics final
    {
    public:
        Graphics(gsl::not_null<Window*> window);
        ~Graphics();
        
    private:
        
        void InitializeVulkan();
        void CreateInstance();
        void SetupDebugMessenger();
        std::vector<gsl::czstring> GetRequiredInstanceExtensions();
        
        static gsl::span<gsl::czstring> GetSuggestedInstanceExtensions();
        static std::vector<VkExtensionProperties> GetSupportedInstanceExtensions();
        static bool AreAllExtensionsSupported(gsl::span<gsl::czstring> extensions);
        
        static std::vector<VkLayerProperties> GetSupportedValidationLayers();
        static bool AreAllLayersSupported(gsl::span<gsl::czstring> layers);
        
        VkInstance instance_ = nullptr;
        VkDebugUtilsMessengerEXT debugMessenger_ = nullptr;
        gsl::not_null<Window*> window_;
        bool validationEnabled_ = false;
    };
}
