cmake_minimum_required(VERSION 3.22)
project(VulkanApp LANGUAGES CXX)

find_package(Vulkan REQUIRED)

include(cmake/Shaders.cmake)
include(FetchContent)
set(FETCHCONTENT_BASE_DIR "${CMAKE_CURRENT_BINARY_DIR}/thirdparty")

# Include glm math
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "Use header-only GLM" FORCE)
set(GLM_BUILD_TESTS OFF CACHE BOOL "Disable GLM tests" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "Disable GLM install targets" FORCE)
FetchContent_Declare(
        glm
        GIT_REPOSITORY "https://github.com/g-truc/glm.git"
        GIT_TAG "1.0.1"
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(glm)

# Include glfw
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Disable GLFW examples" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Disable GLFW tests" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "Disable GLFW documentation" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "Disable GLFW install targets" FORCE)
FetchContent_Declare(
        glfw
        GIT_REPOSITORY "https://github.com/glfw/glfw.git"
        GIT_TAG "3.5.1"
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(glfw)

# Include microsoft GSL
FetchContent_Declare(
        GSL
        GIT_REPOSITORY "https://github.com/microsoft/GSL.git"
        GIT_TAG "v5.0.1"
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(GSL)

# Include spdlog
FetchContent_Declare(
        spdlog
        GIT_REPOSITORY "https://github.com/gabime/spdlog.git"
        GIT_TAG "v1.17.0"
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(spdlog)

file(GLOB_RECURSE VulkanEngineSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.h"
)

add_executable(VulkanApp ${VulkanEngineSources})

target_link_libraries(VulkanApp PRIVATE 
        Vulkan::Vulkan
        Microsoft.GSL::GSL
        glm::glm
        spdlog::spdlog
        glfw
)

target_include_directories(VulkanApp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source")

# Vulkan headers are included explicitly; GLFW should not include OpenGL headers.
target_compile_definitions(VulkanApp PRIVATE GLFW_INCLUDE_NONE)

target_compile_features(VulkanApp PRIVATE cxx_std_20)

target_precompile_headers(VulkanApp PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source/precomp.h")

file(GLOB_RECURSE ShaderSources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.vert"
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.frag"
)

add_shaders(VulkanAppShaders ${ShaderSources})
add_dependencies(VulkanApp VulkanAppShaders)

file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/paving-stones.jpg" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
