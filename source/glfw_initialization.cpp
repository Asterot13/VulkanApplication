#include <glfw_initialization.h>
#include "GLFW/glfw3.h"
#include <precomp.h>
#include <spdlog/spdlog.h>

namespace veng
{
    void glfwErrorCallback(std::int32_t errorCode, gsl::czstring message)
    {
        spdlog::error("GLFW Validation: {}", message);
    }
    
    GlfwInitialization::GlfwInitialization()
    {
        glfwSetErrorCallback(glfwErrorCallback);
        if (glfwInit() != GLFW_TRUE)
        {
            std::exit(EXIT_FAILURE);
        }
    }

    GlfwInitialization::~GlfwInitialization()
    {
        glfwTerminate();
    }
}