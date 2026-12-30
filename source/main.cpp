#include <precomp.h>
#include <glfw_initialization.h>
#include <glm/gtc/matrix_transform.hpp>
#include "glfw_window.h"
#include "graphics.h"
#include "GLFW/glfw3.h"

std::int32_t main(int argc, char* argv[])
{
    const veng::GlfwInitialization _glfw;
    
    veng::Window window("Vulkan Engine", glm::ivec2(800, 600));
    window.TryMoveToMonitor(0);
    
    veng::Graphics graphics(&window);
    
    std::array<veng::Vertex, 4> vertices =
    {
        veng::Vertex({-0.5f, -0.5f, 0.0f}, {0.0f, 1.0f}), // top left
        veng::Vertex({0.5f, -0.5f, 0.0f}, {1.0f, 1.0f}), // top right
        veng::Vertex({-0.5f, 0.5f, 0.0f}, {0.0f, 0.0f}), // bottom left
        veng::Vertex({0.5f, 0.5f, 0.0f}, {1.0f, 0.0f}), // bottom right
    };
    
    veng::BufferHandle vertexBuffer = graphics.CreateVertexBuffer(vertices);
    std::array<uint32_t, 6> indices =
    {
        0, 3, 2, 0, 1, 3
    };
    veng::BufferHandle indexBuffer = graphics.CreateIndexBuffer(indices);

    glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -2.0f));
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), 800.0f / 600.0f, 0.1f, 100.0f);
    
    veng::TextureHandle texture = graphics.CreateTexture("paving-stones.jpg");
    
    while (!window.ShouldClose())
    {
        glfwPollEvents();
        
        if (graphics.BeginFrame())
        {
            graphics.SetViewProjection(view, projection);
            graphics.SetTexture(texture);
            graphics.RenderIndexedBuffer(vertexBuffer, indexBuffer, indices.size());

            graphics.SetModelMatrix(rotation);
            graphics.RenderIndexedBuffer(vertexBuffer, indexBuffer, indices.size());
            graphics.EndFrame();
        }
    }
    
    graphics.DestroyTexture(texture);
    graphics.DestroyBuffer(vertexBuffer);
    graphics.DestroyBuffer(indexBuffer);
    
    return EXIT_SUCCESS;
}
