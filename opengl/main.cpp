
#include <vector>
#include <cassert>

#include "glad/glad.h"
#include <GLFW/glfw3.h>

#include "error.hpp"
#include "mesh.hpp"
#include "texture.hpp"
#include "shader_program.hpp"

int main()
{
    glfwInit();

    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);
    glfwWindowHint(GLFW_FOCUSED, GLFW_TRUE);

    constexpr int windowWidth  = 1024;
    constexpr int windowHeight = 1024;
    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "OPENGL HELLO COMPUTE", nullptr, nullptr);
    
    if (window == nullptr)
    {
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        throw std::runtime_error("Failed to get function loader");
    }

    const GLubyte* vendor   = glGetString(GL_VENDOR);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version  = glGetString(GL_VERSION);

    std::cout << "OpenGL Vendor: "   << vendor   << "\n"
              << "OpenGL Renderer: " << renderer << "\n"
              << "OpenGL Version: "  << version  << "\n" << std::endl;

    GLint maxComputeWorkGroupCount[3] = {0};
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0u, &maxComputeWorkGroupCount[0]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1u, &maxComputeWorkGroupCount[1]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2u, &maxComputeWorkGroupCount[2]);

    GLint maxComputeWorkGroupSize[3] = {0};
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0u, &maxComputeWorkGroupSize[0]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1u, &maxComputeWorkGroupSize[1]);
    glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2u, &maxComputeWorkGroupSize[2]);

    GLint maxComputeWorkGroupInvocations = 0;
    glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &maxComputeWorkGroupInvocations);

    std::cout << "OpenGL Limitations: " << "\n";
	std::cout << "Maximum number of work groups in X dimension: " << maxComputeWorkGroupCount[0] << "\n";
	std::cout << "Maximum number of work groups in Y dimension: " << maxComputeWorkGroupCount[1] << "\n";
	std::cout << "Maximum number of work groups in Z dimension: " << maxComputeWorkGroupCount[2] << "\n";

	std::cout << "Maximum size of a work group in X dimension: " << maxComputeWorkGroupSize[0] << "\n";
	std::cout << "Maximum size of a work group in Y dimension: " << maxComputeWorkGroupSize[1] << "\n";
	std::cout << "Maximum size of a work group in Z dimension: " << maxComputeWorkGroupSize[2] << "\n";

    std::cout << "Number of invocations in a single local work group that may be dispatched to a compute shader: " << maxComputeWorkGroupInvocations << std::endl;

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glViewport(0, 0, windowWidth, windowHeight);

    ShaderProgram* renderProgram = new ShaderProgram(GLSL_SHADERS_DIR "/render.vert", GLSL_SHADERS_DIR "/render.frag");
    ShaderProgram* computeProgram = new ShaderProgram(GLSL_SHADERS_DIR "/shader.comp");

    constexpr int textureWidth  = windowWidth;
    constexpr int textureHeight = windowHeight;
    constexpr int textureUnit = 0;
    Texture* texture = new Texture(textureWidth, textureHeight);

    const std::vector<Vertex> vertices = {
        Vertex{glm::vec3(-1.0f,  1.0f, 0.0f), glm::vec2(0.0f, 1.0f)},
		Vertex{glm::vec3(-1.0f, -1.0f, 0.0f), glm::vec2(0.0f, 0.0f)},
		Vertex{glm::vec3( 1.0f,  1.0f, 0.0f), glm::vec2(1.0f, 1.0f)},
		Vertex{glm::vec3( 1.0f, -1.0f, 0.0f), glm::vec2(1.0f, 0.0f)},
    };

    const std::vector<unsigned int> indices = {
        0u, 1u, 2u,
        2u, 1u, 3u,
    };

    Mesh* screenQuad = new Mesh(vertices, indices, DrawMode::Triangles);

    double lastTime = glfwGetTime();
    double deltaTime = 0.0;
    int frameCount = 0;

    while (!glfwWindowShouldClose(window))
    {
        double currentTime = glfwGetTime();
        deltaTime += currentTime - lastTime;
        lastTime = currentTime;
        frameCount++;

        if (frameCount >= 1000)
        {
            std::cout << "FPS: " << frameCount / deltaTime << std::endl;
            deltaTime = 0.0;
            frameCount = 0;
        }

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        constexpr unsigned int computeLocalSizeX = 32u;
        constexpr unsigned int computeLocalSizeY = 32u;
        constexpr unsigned int computeLocalSizeZ =  1u;
        (void)computeLocalSizeZ;

        constexpr unsigned int computeGlobalSizeX = (textureWidth  + computeLocalSizeX - 1) / computeLocalSizeX;
        constexpr unsigned int computeGlobalSizeY = (textureHeight + computeLocalSizeY - 1) / computeLocalSizeY;
        constexpr unsigned int computeGlobalSizeZ = 1u;

        computeProgram->Use();
        texture->BindImage(textureUnit);
        computeProgram->SetUniform("time", static_cast<float>(currentTime));
        computeProgram->SetUniform("speed", 128.0f);
        computeProgram->SetUniform("textureWidth", static_cast<float>(textureWidth));
        
        glDispatchCompute(computeGlobalSizeX, computeGlobalSizeY, computeGlobalSizeZ);
        glCheckErrors();

        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        glClear(GL_COLOR_BUFFER_BIT);

        renderProgram->Use();
        renderProgram->SetUniform("sampler", textureUnit);
        texture->BindSampler(textureUnit);
        screenQuad->Draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    delete computeProgram;
    delete renderProgram;
    delete texture;
    delete screenQuad;

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
