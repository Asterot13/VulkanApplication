#pragma once
#include "vertex.h"
#include "buffer_handle.h"
#include "texture_handle.h"

namespace veng
{
    class Window;

    struct Frame
    {
        VkSemaphore imageAvailableSignal = VK_NULL_HANDLE;
        VkFence stillRenderingFence = VK_NULL_HANDLE;

        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;

        VkDescriptorSet uniformSet = VK_NULL_HANDLE;
        BufferHandle uniformBuffer;
        void* uniformBufferLocation;
    };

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
        
        // Textures
        TextureHandle CreateTexture(gsl::czstring path);
        TextureHandle CreateImage(glm::ivec2 size, VkFormat imageFormat, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties);
        void TransitionImageLayout(VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout);
        void SetTexture(TextureHandle handle);
        void CopyBufferToImage(VkBuffer buffer, VkImage image, glm::ivec2 imageSize);
        void DestroyTexture(TextureHandle handle);
        VkImageView CreateImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlag);
        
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
        void CreateDepthResources();
        void CreateFramebuffers();
        void CreateCommandPool();
        void CreateCommandBuffers();
        void CreateSignals();
        void CreateDescriptorSetLayouts();
        void CreateDescriptorPools();
        void CreateDescriptorSets();
        void CreateTextureSampler();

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
        std::vector<VkSemaphore> renderFinishedSignals_;
        std::vector<VkImageView> swapChainImageViews_;
        std::vector<VkFramebuffer> swapChainFramebuffers_;
        
        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
        VkRenderPass renderPass = VK_NULL_HANDLE;
        VkPipeline graphicsPipeline = VK_NULL_HANDLE;
        
        VkCommandPool commandPool = VK_NULL_HANDLE;
        
        VkDescriptorSetLayout uniformSetLayout = VK_NULL_HANDLE;
        VkDescriptorPool uniformPool = VK_NULL_HANDLE;
        
        VkDescriptorSetLayout textureSetLayout = VK_NULL_HANDLE;
        VkDescriptorPool texturePool = VK_NULL_HANDLE;
        VkSampler textureSampler = VK_NULL_HANDLE;
        TextureHandle depthTexture;

        std::array<Frame, MAX_BUFFERED_FRAMES> frames;
        std::int32_t currentFrame = 0;
        
        uint32_t currentImageIndex = 0;
        
        gsl::not_null<Window*> window_;
        bool validationEnabled_ = false;
        
        std::array<gsl::czstring, 1> requiredDeviceExtensions_ = 
        {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };
    };
}
