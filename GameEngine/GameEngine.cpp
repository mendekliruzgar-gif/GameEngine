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

#define STB_IMAGE_IMPLEMENTATION
#include "Assets/Textures/stb_image.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
std::string LoadShader(const char* aPath);
unsigned int LoadTexture(const char* path);
void checkGlError(const std::string& context);
void renderObj(const std::string& name, glm::vec3 pos, glm::vec3 scale, glm::vec3 color, GLuint shaderProgram, GLuint textureID);

bool isPerspective = true;
bool spacePressedLastFrame = false;

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

int main(void)
{
    if (!glfwInit())
        return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    GLFWwindow* window;
    window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Game Engine", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        return -1;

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
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader;
	fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int shaderProgram;
	shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    checkGlError("Shader Setup");

    unsigned int defaultTex = LoadTexture("Assets/Textures/Texture1.jpg");

    std::string objects[5] = {
		"Assets/Models/Monkey.obj",
        "Assets/Models/Bike.obj",
        "Assets/Models/Cone.obj",
        "Assets/Models/StreetLight.obj",
		"Assets/Models/Tree.obj",
    };

    std::cout << "Active Loader Mode: " << (ObjLoader::currentLoaderMode == ObjLoader::LoaderMode::Standard ? "Standard" : "Alternative") << std::endl;

    for (int i = 0; i < 5; i++) {
		ObjLoader::LoadModel(objects[i]);
    }

    GLint projLoc = glGetUniformLocation(shaderProgram, "projection");
	GLint lightDirLoc = glGetUniformLocation(shaderProgram, "uLightDir");
    GLint viewLoc = glGetUniformLocation(shaderProgram, "view");

    while (!glfwWindowShouldClose(window)) {
		processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, -4.5f));

        glm::mat4 projection(1.0f);
        if (isPerspective) {
			projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        }
        else {
			projection = glm::ortho(-2.0f, 2.0f, -1.5f, 1.5f, 0.1f, 100.0f);
        }

        glUseProgram(shaderProgram);

        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

		glUniform3f(lightDirLoc, -0.5f, -1.0f, -0.3f);

        renderObj("Assets/Models/Monkey.obj",      glm::vec3(-1.5f,  0.8f, 0.0f), glm::vec3(0.5f),   glm::vec3(1.0f, 0.4f, 0.4f), shaderProgram, defaultTex);
        renderObj("Assets/Models/Monkey.obj",      glm::vec3(-1.5f,  1.6f, 0.0f), glm::vec3(0.3f),   glm::vec3(0.4f, 0.8f, 1.0f), shaderProgram, defaultTex);
        renderObj("Assets/Models/Bike.obj",        glm::vec3( 0.0f,  0.8f, 0.0f), glm::vec3(0.005f), glm::vec3(0.4f, 1.0f, 0.4f), shaderProgram, defaultTex);
        renderObj("Assets/Models/Cone.obj",        glm::vec3( 1.5f,  0.8f, 0.0f), glm::vec3(0.005f), glm::vec3(0.4f, 0.4f, 1.0f), shaderProgram, defaultTex);
        renderObj("Assets/Models/StreetLight.obj", glm::vec3(-0.8f, -0.8f, 0.0f), glm::vec3(0.001f), glm::vec3(1.0f, 1.0f, 0.4f), shaderProgram, defaultTex);
        renderObj("Assets/Models/Tree.obj",        glm::vec3( 0.8f, -0.8f, 0.0f), glm::vec3(0.001f), glm::vec3(1.0f, 0.4f, 1.0f), shaderProgram, defaultTex);

        checkGlError("Render Loop");

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void renderObj(const std::string& name, glm::vec3 pos, glm::vec3 scale, glm::vec3 color, GLuint shaderProgram, GLuint textureID)
{
	Mesh& mesh = ObjLoader::LoadModel(name);

	if (!mesh.isLoaded || mesh.VAO == 0) {
		std::cerr << "[Render] Mesh not loaded: " << name << std::endl;
		return;
	}

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint objColorLoc = glGetUniformLocation(shaderProgram, "uColor");

	glm::mat4 model(1.0f);
	model = glm::translate(model, pos);
	model = glm::scale(model, scale);
	
	glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
	glUniform3f(objColorLoc, color.r, color.g, color.b);

	glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
	glUniform1i(glGetUniformLocation(shaderProgram, "texture1"), 0);

    glBindVertexArray(mesh.VAO);
	glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    bool spacePressedThisFrame = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spacePressedThisFrame && !spacePressedLastFrame) {
        isPerspective = !isPerspective;
        std::cout << (isPerspective ? "Perspective" : "Orthographic") << std::endl;
    }
    spacePressedLastFrame = spacePressedThisFrame;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void checkGlError(const std::string& context)
{
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::cout << "OpenGL Error (" << context << "): code" << err << std::endl;
    }
}

std::string LoadShader(const char* aPath)
{
    std::string shaderCode;
    std::ifstream shaderFile;

    shaderFile.open(aPath);

    std::stringstream shaderStream;
    shaderStream << shaderFile.rdbuf();

    shaderFile.close();
    shaderCode = shaderStream.str();

    return shaderCode;
}

unsigned int LoadTexture(const char* path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);

    if (data) {
        GLenum format = GL_RGB;
        if (nrChannels == 1)
            format = GL_RED;
        else if (nrChannels == 3)
            format = GL_RGB;
        else if (nrChannels == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
        std::cout << "[Texture] Loaded successfully: " << path << std::endl;
    }
    else {
        std::cout << "[Texture] Failed to load texture at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}