#pragma once
#include <glm/vec3.hpp>
#include <vulkan/vulkan_core.h>

namespace veng
{
    struct Vertex
    {
        Vertex() : position(glm::vec3(0.0f)), uv(glm::vec2(0.0f)) {}
        Vertex(glm::vec3 _position, glm::vec2 _uv) : position(_position), uv(_uv) {}
        
        glm::vec3 position;
        glm::vec2 uv;
        
        static VkVertexInputBindingDescription GetBindingDescription()
        {
            VkVertexInputBindingDescription bindingDescription = {};
            bindingDescription.binding = 0;
            bindingDescription.stride = sizeof(Vertex);
            bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
            return bindingDescription;
        }
        
        static std::array<VkVertexInputAttributeDescription, 2> GetAttributeDescriptions()
        {
            std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions = {};
            attributeDescriptions[0].binding = 0;
            attributeDescriptions[0].location = 0;
            attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
            attributeDescriptions[0].offset = offsetof(Vertex, position);
            
            attributeDescriptions[1].binding = 0;
            attributeDescriptions[1].location = 1;
            attributeDescriptions[1].format = VK_FORMAT_R32G32_SFLOAT;
            attributeDescriptions[1].offset = offsetof(Vertex, uv);
            
            return attributeDescriptions;
        }
    };
    
    class vertex
    {
    public:
    
    };
}
