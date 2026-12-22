#include <precomp.h>
#include <glfw_initialization.h>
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
    veng::BufferHandle handle = graphics.CreateVertexBuffer(vertices);
    
    while (!window.ShouldClose())
    {
        glfwPollEvents();
        
        if (graphics.BeginFrame())
        {
            graphics.RenderBuffer(handle, vertices.size());
            graphics.EndFrame();
        }
    }
    
    graphics.DestroyVertexBuffer(handle);
    
    return EXIT_SUCCESS;
}
