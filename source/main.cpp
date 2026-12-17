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
    
    while (!window.ShouldClose())
    {
        glfwPollEvents();
        
        if (graphics.BeginFrame())
        {
            graphics.RenderTriangle();
            graphics.EndFrame();
        }
    }
    
    return EXIT_SUCCESS;
}
