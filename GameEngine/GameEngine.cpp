#include <glad/glad.h>
#include <glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

#include "Assets/ObjLoader/ObjLoader.hpp"
#include "Engine/InputSystem.h"
#include "Engine/SceneParser.h"
#include "Engine/GameLogic.h"
#include "Engine/GameRenderer.h"

#define STB_IMAGE_IMPLEMENTATION
#include "Assets/Textures/stb_image.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
std::string LoadShader(const char* aPath);
unsigned int LoadTexture(const char* path);
void checkGlError(const std::string& context);

unsigned int SCR_WIDTH = 800;
unsigned int SCR_HEIGHT = 600;

int main(void)
{
    if (!glfwInit()) 
    {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    GLFWwindow* window;
    window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Game Engine", NULL, NULL);
    if (!window) 
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) 
    {
        return -1;
    }

    checkGlError("Init GLAD");
    glEnable(GL_DEPTH_TEST);

    ObjLoader::currentLoaderMode = ObjLoader::LoaderMode::Standard;

    std::string vertexCode = LoadShader("Assets/Shaders/VertexShader.glsl");
    std::string fragmentCode = LoadShader("Assets/Shaders/FragmentShader.glsl");

    const char* vertexShaderSource = vertexCode.c_str();
    const char* fragmentShaderSource = fragmentCode.c_str();

    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) 
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" 
                  << infoLog 
                  << std::endl;
    }

    unsigned int fragmentShader;
	fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) 
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" 
                  << infoLog 
                  << std::endl;
    }

    unsigned int shaderProgram;
	shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) 
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" 
                  << infoLog 
                  << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    checkGlError("Shader Setup");

    unsigned int defaultTex = LoadTexture("Assets/Textures/Texture1.jpg");

    std::string objects[5] = 
    {
		"Assets/Models/Monkey.obj",
        "Assets/Models/Bike.obj",
        "Assets/Models/Cone.obj",
        "Assets/Models/StreetLight.obj",
		"Assets/Models/Tree.obj",
    };

    for (int i = 0; i < 5; i++) 
    {
		ObjLoader::LoadModel(objects[i]);
    }

    GameSimulationState simState{};
    std::vector<std::string> scenePaths = 
    {
        "Assets/Scenes/Scene1.scene",
        "Assets/Scenes/Scene2.scene",
        "Assets/Scenes/Scene3.scene"
    };

    for (const auto& path : scenePaths) 
    {
        SceneData loadedScene{};
        if (ParseSceneFile(path, loadedScene)) 
        {
            simState.scenes.push_back(loadedScene);
        }
    }

    if (!simState.scenes.empty()) 
    {
        SwitchToScene(simState, 0);
    }

    InputEdgeState inputEdge{};
    double lastFrameTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) 
    {
        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime);
        lastFrameTime = currentTime;

        FrameInput frameInput = PollFrameInput(window, inputEdge, simState.splitScreenEnabled);
        if (frameInput.quit) 
        {
            glfwSetWindowShouldClose(window, true);
        }

        UpdateSimulation(simState, frameInput, deltaTime);

        RenderConfig renderCfg{ shaderProgram, defaultTex, SCR_WIDTH, SCR_HEIGHT };
        RenderGameFrame(simState, renderCfg);

        checkGlError("Render Loop");

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ObjLoader::ClearCache();
    glDeleteTextures(1, &defaultTex);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(
    GLFWwindow* window, 
    int width, 
    int height)
{
    SCR_WIDTH = static_cast<unsigned int>(width);
    SCR_HEIGHT = static_cast<unsigned int>(height);
    glViewport(0, 0, width, height);
}

void checkGlError(
    const std::string& context)
{
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) 
    {
        std::cout << "OpenGL Error (" 
                  << context 
                  << "): code" 
                  << err 
                  << std::endl;
    }
}

std::string LoadShader(
    const char* aPath)
{
    std::string shaderCode;
    std::ifstream shaderFile(aPath);

    if (!shaderFile.is_open()) 
    {
        std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: "
                  << aPath
                  << std::endl;
        return "";
    }
    std::stringstream shaderStream;
    shaderStream << shaderFile.rdbuf();

    shaderFile.close();
    shaderCode = shaderStream.str();

    return shaderCode;
}

unsigned int LoadTexture(
    const char* path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);

    if (data) 
    {
        GLenum format = GL_RGB;
        if (nrChannels == 1 )
        {
            format = GL_RED;
        }
        else if (nrChannels == 3) 
        {
            format = GL_RGB;
        }
        else if (nrChannels == 4) 
        {
            format = GL_RGBA;
        }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
        std::cout << "[Texture] Loaded successfully: " 
                  << path 
                  << std::endl;
    }
    else 
    {
        std::cout << "[Texture] Failed to load texture at path: " 
                  << path 
                  << std::endl;
    }

    return textureID;
}