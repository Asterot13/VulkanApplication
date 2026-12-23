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
    
    std::array<veng::Vertex, 3> vertices =
    {
        veng::Vertex{glm::vec3{0.0f, -0.5f, 0.0f}, glm::vec3{1.0f, 0.0f, 0.0f}},
        veng::Vertex{glm::vec3{0.5f, 0.5f, 0.0f}, glm::vec3{0.0f, 1.0f, 0.0f}},
        veng::Vertex{glm::vec3{-0.5f, 0.5f, 0.0f}, glm::vec3{0.0f, 0.0f, 1.0f}},
    };
    
    veng::BufferHandle vertexBuffer = graphics.CreateVertexBuffer(vertices);
    std::array<uint32_t, 3> indices =
    {
        0, 1, 2,
    };
    veng::BufferHandle indexBuffer = graphics.CreateIndexBuffer(indices);
    
    glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -2.0f));
    glm::mat4 projection = glm::perspective(glm::radians(60.0f), 800.0f / 600.0f, 0.1f, 100.0f);
    graphics.SetViewProjection(view, projection);
    
    while (!window.ShouldClose())
    {
        glfwPollEvents();
        
        if (graphics.BeginFrame())
        {
            graphics.RenderIndexedBuffer(vertexBuffer, indexBuffer, indices.size());
            graphics.EndFrame();
        }
    }
    
    graphics.DestroyBuffer(vertexBuffer);
    graphics.DestroyBuffer(indexBuffer);
    
    return EXIT_SUCCESS;
}
