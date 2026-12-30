# Vulkan Application

A C++20 and Vulkan demo of **depth testing**. The app opens an 800 × 600 window and draws two intersecting squares against a black background. Both use the same paving stone texture. One faces the camera, and the other is rotated 45° around the Y axis.

Look at the line where the squares intersect. On one side, the first square is closer to the camera. On the other, the rotated square is closer. The renderer draws the same mesh twice with different model matrices, and the depth test determines which surface is visible at each pixel.

## How rendering works

- **Geometry.** Four vertices store positions and UV coordinates. Six indices form two triangles. Both squares share the same vertex and index buffers. The renderer uploads the data to GPU memory through staging buffers.
- **Camera and transforms.** A uniform buffer (`set = 0`) holds the view and perspective projection matrices. The renderer passes the model matrix to the vertex shader through push constants. The shader computes the clip-space position as `projection × view × model × position`.
- **Texturing.** `stb_image` decodes [paving-stones.jpg](paving-stones.jpg) into RGBA pixels. The fragment shader uses the UV coordinates to sample the texture through a `sampler2D` (`set = 1`) with linear filtering.
- **Depth testing.** Each frame starts with the `VK_FORMAT_D32_SFLOAT` depth buffer cleared to `1.0`. A fragment passes the depth comparison if its depth is less than the stored value (`VK_COMPARE_OP_LESS`). Passing fragments update the depth buffer. The pipeline also checks that the stored depth falls within the inclusive range `[0.0, 1.0]`.
- **Frames in flight.** The renderer alternates between two frame slots. Each has its own command buffer, camera uniform buffer, descriptor set, image-available semaphore, and fence. Each swapchain image has its own render-finished semaphore for presentation.
- **Presentation.** GLFW creates the window and handles events. The swapchain uses `MAILBOX` presentation mode when available and falls back to `FIFO`.

## Build and run on Windows

### Requirements

The included `windows-msvc` preset requires the following tools and hardware.

- Visual Studio 2022 or Build Tools 2022 with the x64 C++ toolchain and Windows SDK
- [CMake](https://cmake.org/download/) 3.22 or later and [Git](https://git-scm.com/downloads)
- [Vulkan SDK](https://vulkan.lunarg.com/sdk/home#windows) with the `glslc` shader compiler
- A Vulkan GPU and driver that support `VK_KHR_swapchain`, the `VK_FORMAT_D32_SFLOAT` depth format, and both the `depthBounds` and `depthClamp` features

The first CMake configuration needs access to GitHub to download GLFW, GLM, Microsoft GSL, and spdlog through `FetchContent`. The repository includes `stb_image`.

### Debug build

Run these commands in PowerShell from the repository root.

```powershell
cmake --preset windows-msvc
cmake --build --preset debug

Push-Location .\build\windows-msvc
.\Debug\VulkanApp.exe
Pop-Location
```

For a Release build, run `cmake --build --preset release` from the repository root, then launch `.\Release\VulkanApp.exe` from `build/windows-msvc`.

**Working directory.** The app looks for `basic.vert.spv`, `basic.frag.spv`, and `paving-stones.jpg` in the current working directory. CMake places all three files in `build/windows-msvc`. If you launch the app from an IDE, set its working directory to that folder.

Debug builds enable `VK_LAYER_KHRONOS_validation` when available. The app logs Vulkan warnings and errors to the console through spdlog.

## Source guide

| File | What it does |
| --- | --- |
| [source/main.cpp](source/main.cpp) | Defines the mesh, sets up the camera, rotates the second square, and runs the render loop |
| [source/graphics.h](source/graphics.h) and [source/graphics.cpp](source/graphics.cpp) | Define and implement `veng::Graphics`, from device selection to GPU command submission |
| [source/glfw_window.cpp](source/glfw_window.cpp) | Creates the window, queries its dimensions, and handles monitor selection |
| [shaders/basic.vert](shaders/basic.vert) and [shaders/common.glsl](shaders/common.glsl) | Transform vertices and declare the camera uniform buffer |
| [shaders/basic.frag](shaders/basic.frag) | Samples the texture to determine the fragment color |
| [cmake/Shaders.cmake](cmake/Shaders.cmake) | Compiles GLSL shaders to SPIR-V at build time |

## Try it

In [source/main.cpp](source/main.cpp), change `glm::radians(45.0f)` to `glm::radians(-45.0f)` and rebuild. The opposite half of the rotated square now appears in front, even though the draw order stays the same.

## Known limitation

Resizing recreates the swapchain and depth buffer. The camera projection still uses the original 4:3 aspect ratio, so other window proportions can stretch the scene.
