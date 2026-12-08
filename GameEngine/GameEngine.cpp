#include <glad/glad.h>
#include <glfw3.h>
#include <iostream>
#include <vector>
#include <string>
#define STB_IMAGE_IMPLEMENTATION
#include "Engine/Resources/TextureManager.h"
#include "Engine/Resources/MeshManager.h"
#include "Engine/Core/ECS.h"
#include "Engine/Core/Components.h"
#include "Engine/Input/InputSystem.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneParser.h"
#include "Engine/Logic/GameLogic.h"
#include "Engine/Render/GameRenderer.h"

namespace
{
    unsigned int gWindowWidth = 800;
    unsigned int gWindowHeight = 600;

    void FramebufferSizeCallback(
        GLFWwindow* window, 
        int width, 
        int height)
    {
        (void)window;
        if (width < 0 
         || height < 0)
        {
            std::cerr << "[Main] Warning: FramebufferSizeCallback received negative size ("
                      << width 
                      << "x" 
                      << height 
                      << ")" 
                      << std::endl;
            return;
        }
        gWindowWidth = static_cast<unsigned int>(width);
        gWindowHeight = static_cast<unsigned int>(height);
        glViewport(0, 0, width, height);
        std::cout << "[Main] Window resized: " 
                  << gWindowWidth 
                  << "x" 
                  << gWindowHeight
                  << std::endl;
    }

    void CheckGlError(
        const std::string& context)
    {
        GLenum err = GL_NO_ERROR;
        int errorCount = 0;
        while ((err = glGetError()) != GL_NO_ERROR)
        {
            ++errorCount;
            std::cerr << "[GLCheck] OpenGL Error in '" 
                     << context
                     << "' (#" 
                     << errorCount 
                     << "): code 0x"
                     << std::hex 
                     << err 
                     << std::dec 
                     << std::endl;
        }
        if (errorCount > 0)
        {
            std::cerr << "[GLCheck] Context '" 
                      << context 
                      << "' reported "
                      << errorCount 
                      << " OpenGL error(s)" 
                      << std::endl;
        }
    }

    GLFWwindow* InitializeWindowAndGL()
    {
        std::cout << "[Main] Initializing GLFW" 
                  << std::endl;
        if (!glfwInit())
        {
            std::cerr << "[Main] ERROR: glfwInit() failed!" 
                      << std::endl;
            return nullptr;
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_DEPTH_BITS, 24);
        GLFWwindow* window = glfwCreateWindow(
            static_cast<int>(gWindowWidth),
            static_cast<int>(gWindowHeight),
            "Game Engine",
            nullptr,
            nullptr);
        if (!window)
        {
            std::cerr << "[Main] ERROR: glfwCreateWindow() failed ("
                      << gWindowWidth 
                      << "x" 
                      << gWindowHeight 
                      << ")" 
                      << std::endl;
            glfwTerminate();
            return nullptr;
        }
        glfwMakeContextCurrent(window);
        glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
        std::cout << "[Main] GLFW window created and context bound ("
                  << gWindowWidth 
                  << "x" 
                  << gWindowHeight 
                  << ")" 
                  << std::endl;
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        {
            std::cerr << "[Main] ERROR: gladLoadGLLoader() failed!" 
                      << std::endl;
            glfwDestroyWindow(window);
            glfwTerminate();
            return nullptr;
        }
        std::cout << "[Main] GLAD loaded OpenGL successfully. Vendor: "
                  << (glGetString(GL_VENDOR) 
                      ? reinterpret_cast<const char*>(glGetString(GL_VENDOR)) 
                      : "unknown")
                  << " | Renderer: "
                  << (glGetString(GL_RENDERER) 
                      ? reinterpret_cast<const char*>(glGetString(GL_RENDERER)) 
                      : "unknown")
                  << " | Version: "
                  << (glGetString(GL_VERSION) 
                      ? reinterpret_cast<const char*>(glGetString(GL_VERSION)) 
                      : "unknown")
                  << std::endl;
        CheckGlError("Init GLAD");
        glEnable(GL_DEPTH_TEST);
        CheckGlError("Enable Depth Test");
        return window;
    }

    void PreloadModels()
    {
        const std::vector<std::string> models =
        {
            "Monkey.obj",
            "Bike.obj",
            "Cone.obj",
            "StreetLight.obj",
            "Tree.obj"
        };
        std::cout << "[Main] Preloading " 
                  << models.size() 
                  << " models" 
                  << std::endl;
        for (const auto& modelName : models)
        {
            std::cout << "[Main] Requesting preload for model: '" 
                      << modelName 
                      << "'"
                      << std::endl;
            ObjLoader::LoadModel(modelName);
        }
        std::cout << "[Main] Model preloading finished" 
                  << std::endl;
    }

    void LoadScenesIntoState(
        GameSimulationState& simState)
    {
        const std::vector<std::string> scenePaths =
        {
            "Scene1.scene",
            "Scene2.scene",
            "Scene3.scene"
        };

        std::cout << "[Main] Loading " 
                  << scenePaths.size() 
                  << " scene files" 
                  << std::endl;
        for (const auto& path : scenePaths)
        {
            SceneData loadedScene{};
            if (SceneParser::ParseSceneFile(path, loadedScene))
            {
                simState.scenes.push_back(loadedScene);
                std::cout << "[Main] Registered scene '" 
                          << loadedScene.name
                          << "' (total loaded scenes: " 
                          << simState.scenes.size() 
                          << ")"
                          << std::endl;
            }
            else
            {
                std::cerr << "[Main] Warning: Failed to parse scene file '" 
                          << path
                          << "', skipping" 
                          << std::endl;
            }
        }
        if (!simState.scenes.empty())
        {
            std::cout << "[Main] Activating initial scene at index 0" 
                      << std::endl;
            SwitchToScene(simState, 0);
        }
        else
        {
            std::cerr << "[Main] ERROR: No scenes were loaded into GameSimulationState!"
                      << std::endl;
        }
    }

    void ShutdownEngine(
        GLuint shaderProgram, 
        GLuint defaultTexture, 
        GLFWwindow* window)
    {
        std::cout << "[Main] Starting engine shutdown sequence" 
                  << std::endl;
        EntityManager::GetEntityManager().DestroyAllEntities();
        TextureManager::ClearCache();
        ObjLoader::ClearCache();
        if (defaultTexture != 0)
        {
            std::cout << "[Main] Deleting default texture ID: " 
                      << defaultTexture 
                      << std::endl;
            glDeleteTextures(1, &defaultTexture);
        }
        else
        {
            std::cerr << "[Main] Warning: defaultTexture ID was 0 during shutdown"
                      << std::endl;
        }
        if (shaderProgram != 0)
        {
            std::cout << "[Main] Deleting shader program ID: " 
                      << shaderProgram 
                      << std::endl;
            glDeleteProgram(shaderProgram);
        }
        else
        {
            std::cerr << "[Main] Warning: shaderProgram ID was 0 during shutdown"
                      << std::endl;
        }
        CheckGlError("Shutdown GL Cleanup");
        if (window)
        {
            std::cout << "[Main] Destroying GLFW window and terminating GLFW" 
                      << std::endl;
            glfwDestroyWindow(window);
        }
        glfwTerminate();
        std::cout << "[Main] Engine shutdown complete." 
                  << std::endl;
    }
}

int main(void)
{
    std::cout << "[Main] GameEngine Boot" 
              << std::endl;
    GLFWwindow* window = InitializeWindowAndGL();
    if (!window)
    {
        std::cerr << "[Main] FATAL: Window/OpenGL initialization failed. Exiting."
                  << std::endl;
        return -1;
    }
    GLuint shaderProgram = CreateShaderProgram(
        "Assets/Shaders/VertexShader.glsl",
        "Assets/Shaders/FragmentShader.glsl");
    if (shaderProgram == 0)
    {
        std::cerr << "[Main] ERROR: Shader program creation failed; continuing with program ID 0"
                  << std::endl;
    }
    CheckGlError("Shader Setup");
    GLuint defaultTex = TextureManager::LoadTexture("Texture1.jpg");
    if (defaultTex == 0)
    {
        std::cerr << "[Main] Warning: Failed to load default texture 'Texture1.jpg'"
                  << std::endl;
    }
    CheckGlError("Default Texture Load");
    PreloadModels();
    CheckGlError("Model Preload");
    GameSimulationState simState{};
    simState.defaultTexture = defaultTex;
    LoadScenesIntoState(simState);
    CheckGlError("Initial Scene Instantiation");
    InputEdgeState inputEdge{};
    double lastFrameTime = glfwGetTime();
    unsigned long long frameIndex = 0;
    std::cout << "[Main] Entering main simulation loop" 
              << std::endl;
    while (!glfwWindowShouldClose(window))
    {
        ++frameIndex;
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime);
        lastFrameTime = currentTime;
        std::cout << "\n[Main] Frame #" 
            << frameIndex
            << " | time = " 
            << currentTime
            << " | delta time = " 
            << deltaTime
            << std::endl;
        FrameInput frameInput = PollFrameInput(window, inputEdge, simState.splitScreenEnabled);
        if (frameInput.quit)
        {
            std::cout << "[Main] Quit flag set; signaling GLFW window close" 
                      << std::endl;
            glfwSetWindowShouldClose(window, true);
        }
        UpdateSimulation(simState, frameInput, deltaTime);
        RenderConfig renderCfg{ shaderProgram, defaultTex, gWindowWidth, gWindowHeight };
        RenderGameFrame(simState, renderCfg);
        CheckGlError("Render Loop");
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    std::cout << "[Main] Exited main loop after " << frameIndex << " frames" << std::endl;
    ShutdownEngine(shaderProgram, defaultTex, window);
    return 0;
}