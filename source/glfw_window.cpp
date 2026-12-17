#include <precomp.h>
#include <glfw_window.h>
#include "glfw_monitor.h"
#include "GLFW/glfw3.h"

namespace veng
{
    Window::Window(gsl::czstring name, glm::ivec2 size)
    {
        //glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        window_ = glfwCreateWindow(size.x, size.y, name, nullptr, nullptr);
        if (window_ == nullptr)
        {
            std::exit(EXIT_FAILURE);
        }
    }

    Window::~Window()
    {
        glfwDestroyWindow(window_);
    }

    glm::ivec2 Window::GetWindowSize() const
    {
        glm::ivec2 size;
        glfwGetWindowSize(window_, &size.x, &size.y);
        return size;
    }

    glm::ivec2 Window::GetFramebufferSize() const
    {
        glm::ivec2 FrameBufferSize;
        glfwGetFramebufferSize(window_, &FrameBufferSize.x, &FrameBufferSize.y);
        return FrameBufferSize;
    }

    bool Window::ShouldClose() const
    {
        return glfwWindowShouldClose(window_);
    }

    GLFWwindow* Window::GetHandle() const
    {
        return window_;
    }

    bool Window::TryMoveToMonitor(std::uint16_t monitorIndex) const
    {
        gsl::span<GLFWmonitor*> monitors = veng::GetMonitors();
        if (monitorIndex < monitors.size())
        {
            MoveWindowToMonitor(window_, monitors[monitorIndex]);
            return true;
        }
        return false;
    }
}