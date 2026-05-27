
#include <iostream>
#include "renderer.hpp"
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define UNUSED(x) ((void)(x))

static void FrameBufferResizeCallback(GLFWwindow* window, int width, int height)
{
    UNUSED(width), UNUSED(height);
    Renderer* renderer = static_cast<Renderer*>(glfwGetWindowUserPointer(window));
    renderer->SetFramebufferResized();
}

int main()
{
    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);
    glfwWindowHint(GLFW_FOCUSED, GLFW_TRUE);

    constexpr int windowWidth  = 800;
    constexpr int windowHeight = 600;
    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "VULKAN HELLO COMPUTE", nullptr, nullptr);

    constexpr uint32_t PARTICLE_COUNT = 8192u;

    const std::string vertexShaderPath   = SPIRV_SHADERS_DIR "/render_vertMain.spv";
    const std::string fragmentShaderPath = SPIRV_SHADERS_DIR "/render_fragMain.spv";
    const std::string computeShaderPath  = SPIRV_SHADERS_DIR "/particle_compMain.spv";
    Renderer* renderer = new Renderer(window, vertexShaderPath, fragmentShaderPath, computeShaderPath, PARTICLE_COUNT);

    glfwSetWindowUserPointer(window, renderer);
    glfwSetFramebufferSizeCallback(window, FrameBufferResizeCallback);

    double lastTime = glfwGetTime();

    double lastFrameTime = lastTime;
    uint32_t frameCount = 0u;

    while (!glfwWindowShouldClose(window))
	{
        glfwPollEvents();

        const double currTime = glfwGetTime();
        const double deltaTime = currTime - lastTime;
        frameCount++;

        if (frameCount >= 1000u)
        {
            std::cout << "FPS: " << static_cast<uint32_t>(frameCount / (currTime - lastFrameTime)) << std::endl;
            lastFrameTime = currTime;
            frameCount = 0u;
        }

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        renderer->DrawFrame(window, deltaTime * 1000.0);

        lastTime = currTime;
	}

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

