#pragma once
#include "vertex.h"
#include "buffer_handle.h"

namespace veng
{
    class Window;
    class Graphics final
    {
    
    struct QueueFamilyIndices
    {
        std::optional<uint32_t> graphicsFamily = std::nullopt;
        std::optional<uint32_t> presentFamily = std::nullopt;
        
        bool IsValid() const { return graphicsFamily.has_value() && presentFamily.has_value(); }
        
    };
        
     struct SwapChainProperties
     {
         VkSurfaceCapabilitiesKHR surfaceCapabilities;
         std::vector<VkSurfaceFormatKHR> surfaceFormats;
         std::vector<VkPresentModeKHR> presentModes;
         
         bool IsValid() const { return !surfaceFormats.empty() && !presentModes.empty(); }
     };
    
    public:
        Graphics(gsl::not_null<Window*> window);
        ~Graphics();
        
        bool BeginFrame();
        void SetModelMatrix(glm::mat4 modelMatrix);
        void SetViewProjection(glm::mat4 view, glm::mat4 Projection);
        void RenderBuffer(BufferHandle handle, uint32_t vertexCount);
        void RenderIndexedBuffer(BufferHandle vertexBuffer, BufferHandle indexBuffer, uint32_t indexCount);
        void EndFrame();
        
        // Buffers
        BufferHandle CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
        BufferHandle CreateVertexBuffer(gsl::span<Vertex> vertices);
        BufferHandle CreateIndexBuffer(gsl::span<uint32_t> indices);
        void DestroyBuffer(BufferHandle handle);
        VkCommandBuffer BeginTransientCommandBuffer();
        void EndTransientCommandBuffer(VkCommandBuffer buffer);
        void CreateUniformBuffers();
        
    private:
        
        // Initialization
        void InitializeVulkan();
        void CreateInstance();
        void SetupDebugMessenger();
        void CreateLogicalDeviceAndQueues();
        void CreateSurface();
        void CreateSwapChain();
        void CreateImageViews();
        void CreateRenderPass();
        void CreateGraphicsPipeline();
        void CreateFramebuffers();
        void CreateCommandPool();
        void CreateCommandBuffers();
        void CreateSignals();
        void CreateDescriptorSetLayout();
        void CreateDescriptorPool();
        void CreateDescriptorSets();
        
        void RecreateSwapChain();
        void CleanupSwapChain();
        
        // Rendering
        void BeginCommands();
        void EndCommands();
        
        // Extensions
        std::vector<gsl::czstring> GetRequiredInstanceExtensions();
        static gsl::span<gsl::czstring> GetSuggestedInstanceExtensions();
        static std::vector<VkExtensionProperties> GetSupportedInstanceExtensions();
        static bool AreAllExtensionsSupported(gsl::span<gsl::czstring> extensions);
        
        // Validation Layers
        static std::vector<VkLayerProperties> GetSupportedValidationLayers();
        static bool AreAllLayersSupported(gsl::span<gsl::czstring> layers);
        
        // Physical devices
        void PickPhysicalDevice();
        std::vector<VkPhysicalDevice> GetAvailablePhysicalDevices();
        bool IsDeviceSuitable(VkPhysicalDevice device);
        bool AreAllDeviceExtensionsSupported(VkPhysicalDevice device);
        std::vector<VkExtensionProperties> GetDeviceAvailableExtensions(VkPhysicalDevice device);
        QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device);
        uint32_t FindMemoryType(uint32_t typeBitFilter, VkMemoryPropertyFlags requiredProperties);
        
        // Swap chain
        SwapChainProperties GetSwapChainProperties(VkPhysicalDevice device) const;
        VkSurfaceFormatKHR ChooseSwapSurfaceFormat(gsl::span<VkSurfaceFormatKHR> availableFormats);
        VkPresentModeKHR ChooseSwapPresentMode(gsl::span<VkPresentModeKHR> availablePresentModes);
        VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);
        uint32_t ChooseSwapImageCount(const VkSurfaceCapabilitiesKHR& capabilities);
        
        // Graphics pipeline
        VkShaderModule CreateShaderModule(gsl::span<uint8_t> buffer);
        VkViewport GetViewport();
        VkRect2D GetScissor();
        
        // Members and properties
        VkInstance instance_ = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT debugMessenger_ = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
        VkDevice logicalDevice_ = VK_NULL_HANDLE;
        VkQueue graphicsQueue_ = VK_NULL_HANDLE;
        VkQueue presentQueue_ = VK_NULL_HANDLE;
        
        VkSurfaceKHR surface_ = VK_NULL_HANDLE;
        VkSwapchainKHR swapChain_ = VK_NULL_HANDLE;
        VkSurfaceFormatKHR surfaceFormat;
        VkPresentModeKHR presentMode;
        VkExtent2D extent;
        
        std::vector<VkImage> swapChainImages_;
        std::vector<VkImageView> swapChainImageViews_;
        std::vector<VkFramebuffer> swapChainFramebuffers_;
        
        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
        VkRenderPass renderPass = VK_NULL_HANDLE;
        VkPipeline graphicsPipeline = VK_NULL_HANDLE;
        VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
        
        VkCommandPool commandPool = VK_NULL_HANDLE;
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
        
        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        BufferHandle uniformBuffer;
        void* uniformBufferLocation;
        
        VkSemaphore imageAvailableSignal = VK_NULL_HANDLE;
        std::vector<VkSemaphore> renderFinishedSignals;
        VkFence stillRenderingFence = VK_NULL_HANDLE;
        
        uint32_t currentImageIndex = 0;
        
        gsl::not_null<Window*> window_;
        bool validationEnabled_ = false;
        
        std::array<gsl::czstring, 1> requiredDeviceExtensions_ = 
        {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };
    };
}
