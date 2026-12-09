#pragma once
#include <vulkan/vulkan.h>
#include "glfw_window.h"

namespace veng
{
    class Graphics final
    {
    public:
        Graphics(gsl::not_null<Window*> window);
        ~Graphics();
        
        void InitializeVulkan();
        void CreateInstance();
        gsl::span<gsl::czstring> GetSuggestedExtensions();
        
    private:
        VkInstance instance_ = nullptr;
        gsl::not_null<Window*> window_;
    };
}
