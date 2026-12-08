#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "../Core/Camera.h"
#include "../Core/Components.h"
#include "../Core/ECS.h"
#include "../Resources/MeshManager.h"
#include "../Resources/TextureManager.h"
#include "../Logic/GameLogic.h"

struct RenderConfig 
{
    GLuint shaderProgram = 0;
    GLuint defaultTexture = 0;
    unsigned int windowWidth = 800;
    unsigned int windowHeight = 600;
};

inline std::string LoadShaderSource(
    const char* shaderPath)
{
    if (!shaderPath 
      || shaderPath[0] == '\0')
    {
        std::cerr << "[Renderer] ERROR: LoadShaderSource received null or empty path"
                  << std::endl;
        return "";
    }
    std::ifstream file(shaderPath);
    if (!file.is_open())
    {
        std::cerr << "[Renderer] ERROR: Failed to open shader file: '"
                  << shaderPath 
                  << "'" 
                  << std::endl;
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    std::string source = buffer.str();
    std::cout << "[Renderer] Loaded shader file '" 
              << shaderPath
              << "' (" 
              << source.size() 
              << " bytes)" 
              << std::endl;
    return source;
}

inline GLuint CompileShaderStage(
    GLenum stageType, 
    const char* source, 
    const char* stageName)
{
    if (!source 
      || source[0] == '\0')
    {
        std::cerr << "[Renderer] ERROR: Cannot compile empty shader source for stage '"
                  << stageName 
                  << "'" 
                  << std::endl;
        return 0;
    }
    GLuint shaderID = glCreateShader(stageType);
    std::cout << "[Renderer] Compiling " 
              << stageName
              << " shader (ID: " 
              << shaderID 
              << ")" 
              << std::endl;
    glShaderSource(shaderID, 1, &source, nullptr);
    glCompileShader(shaderID);
    GLint success = 0;
    glGetShaderiv(shaderID, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[1024];
        glGetShaderInfoLog(shaderID, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "[Renderer] ERROR: " 
                  << stageName
                  << " shader compilation failed (ID: " 
                  << shaderID 
                  << "):\n"
                  << infoLog 
                  << std::endl;
        glDeleteShader(shaderID);
        return 0;
    }
    std::cout << "[Renderer] " 
              << stageName
              << " shader compiled successfully (ID: " 
              << shaderID 
              << ")" 
              << std::endl;
    return shaderID;
}

inline GLuint CreateShaderProgram(
    const char* vertexPath, 
    const char* fragmentPath)
{
    std::cout << "[Renderer] Building shader program from VS='"
              << (vertexPath 
                  ? vertexPath 
                  : "<null>")
              << "' and FS='"
              << (fragmentPath 
                  ? fragmentPath 
                  : "<null>") 
              << "'" 
              << std::endl;
    std::string vsSource = LoadShaderSource(vertexPath);
    std::string fsSource = LoadShaderSource(fragmentPath);
    if (vsSource.empty() 
     || fsSource.empty())
    {
        std::cerr << "[Renderer] ERROR: Aborting shader program creation due to missing shader source"
                  << std::endl;
        return 0;
    }
    GLuint vertexShader = CompileShaderStage(GL_VERTEX_SHADER, vsSource.c_str(), "VERTEX");
    GLuint fragmentShader = CompileShaderStage(GL_FRAGMENT_SHADER, fsSource.c_str(), "FRAGMENT");
    if (vertexShader == 0 
     || fragmentShader == 0)
    {
        if (vertexShader != 0)
        {
            glDeleteShader(vertexShader);
        }
        if (fragmentShader != 0)
        {
            glDeleteShader(fragmentShader);
        }
        std::cerr << "[Renderer] ERROR: Shader stage compilation failed; program not linked"
                  << std::endl;
        return 0;
    }
    GLuint programID = glCreateProgram();
    glAttachShader(programID, vertexShader);
    glAttachShader(programID, fragmentShader);
    glLinkProgram(programID);
    GLint linkSuccess = 0;
    glGetProgramiv(programID, GL_LINK_STATUS, &linkSuccess);
    if (!linkSuccess)
    {
        char infoLog[1024];
        glGetProgramInfoLog(programID, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "[Renderer] ERROR: Shader program linking failed (ID: "
                  << programID 
                  << "):\n" 
                  << infoLog 
                  << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        glDeleteProgram(programID);
        return 0;
    }
    glDetachShader(programID, vertexShader);
    glDetachShader(programID, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    std::cout << "[Renderer] Shader program linked successfully (ID: "
              << programID 
              << ")" 
              << std::endl;
    return programID;
}

inline GLuint ResolveEntityRenderTexture(
    Entity entity, 
    GLuint fallbackTextureID)
{
    EntityManager& ecs = EntityManager::GetEntityManager();
    if (!ecs.StorageHasComponent<TextureComponent>(entity))
    {
        return fallbackTextureID;
    }
    auto& texComp = ecs.GetStorageComponent<TextureComponent>(entity);
    if (texComp.textureID != 0)
    {
        return texComp.textureID;
    }
    if (texComp.texturePath.empty())
    {
        std::cerr << "[Renderer] Warning: Entity " 
                  << entity
                  << " has TextureComponent with empty texturePath, using fallback ID "
                  << fallbackTextureID 
                  << std::endl;
        return fallbackTextureID;
    }

    texComp.textureID = TextureManager::GetOrLoadTexture(texComp.texturePath, fallbackTextureID);
    std::cout << "[Renderer] Resolved texture '" 
              << texComp.texturePath
              << "' for entity " 
              << entity 
              << " -> ID: " 
              << texComp.textureID 
              << std::endl;
    return texComp.textureID;
}

inline void DrawMeshInstance(
    const MeshComponent& meshComp,
    const PositionComponent& posComp,
    GLuint shaderProgram,
    GLuint textureID)
{
    const Mesh* meshPtr = meshComp.cachedMesh;
    if (!meshPtr 
     || !meshPtr->isLoaded 
      || meshPtr->VAO == 0) 
    {
        std::cout << "[Renderer] Resolving mesh on demand for '"
                  << meshComp.modelPath 
                  << "'" 
                  << std::endl;
        meshPtr = &ObjLoader::LoadModel(meshComp.modelPath);
    }
    if (!meshPtr 
     || !meshPtr->isLoaded 
      || meshPtr->VAO == 0)
    {
        std::cerr << "[Renderer] ERROR: Cannot draw invalid/unloaded mesh for model '"
                  << meshComp.modelPath 
                  << "'" 
                  << std::endl;
        return;
    }

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint objColorLoc = glGetUniformLocation(shaderProgram, "uColor");
    GLint texLoc = glGetUniformLocation(shaderProgram, "texture1");

    glm::mat4 model(1.0f);
    model = glm::translate(model, posComp.position);
    model = glm::scale(model, posComp.scale);
    model = glm::rotate(model, glm::radians(posComp.rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(posComp.rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(posComp.rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(objColorLoc, meshComp.color.r, meshComp.color.g, meshComp.color.b);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(texLoc, 0);
    glBindVertexArray(meshPtr->VAO);
    glDrawElements(GL_TRIANGLES, meshPtr->indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

inline void RenderPlayerViewport(
    int playerIndex,
    int activePlayers,
    const GameSimulationState& simState,
    const RenderConfig& renderConfig)
{
    if (renderConfig.windowHeight == 0
     || renderConfig.windowWidth == 0)
    {
        std::cerr << "[Renderer] Warning: Skipping viewport for player " 
                  << playerIndex
                  << " due to zero window dimensions ("
                  << renderConfig.windowWidth 
                  << "x" 
                  << renderConfig.windowHeight 
                  << ")"
                  << std::endl;
        return;
    }
    if (renderConfig.shaderProgram == 0)
    {
        std::cerr << "[Renderer] ERROR: RenderPlayerViewport called with shaderProgram == 0"
                  << std::endl;
        return;
    }
    int viewportX = 0;
    int viewportY = 0;
    int viewportWidth = static_cast<int>(renderConfig.windowWidth);
    int viewportHeight = static_cast<int>(renderConfig.windowHeight);
    if (activePlayers == 2)
    {
        viewportHeight = static_cast<int>(renderConfig.windowHeight) / 2;
        if (viewportHeight <= 0)
        {
            std::cerr << "[Renderer] Warning: Split-screen viewport height = ("
                      << viewportHeight 
                      << ")" 
                      << std::endl;
            return;
        }
        viewportY = (playerIndex == 0) ? viewportHeight : 0;
    }
    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewportX, viewportY, viewportWidth, viewportHeight);
    if (playerIndex == 0)
    {
        glClearColor(0.16f, 0.24f, 0.28f, 1.0f);
    }
    else
    {
        glClearColor(0.24f, 0.18f, 0.26f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    EntityManager& ecs = EntityManager::GetEntityManager();
    const auto& entities = ecs.GetAllEntities();
    FlyingCamera viewerCam;
    Entity viewerEntity = static_cast<Entity>(-1);
    bool foundViewer = false;

    for (Entity entity : entities)
    {
        if (!foundViewer 
          && ecs.StorageHasComponent<PlayerComponent>(entity)
          && ecs.StorageHasComponent<PositionComponent>(entity))
        {
            const auto& playerComp = ecs.GetStorageComponent<PlayerComponent>(entity);
            if (playerComp.playerIndex == playerIndex)
            {
                const auto& posComp = ecs.GetStorageComponent<PositionComponent>(entity);
                viewerCam.position = posComp.position;
                viewerCam.yaw = playerComp.yaw;
                viewerCam.pitch = playerComp.pitch;
                viewerEntity = entity;
                foundViewer = true;
                //std::cout << "[Renderer] Player " 
                //          << (playerIndex + 1)
                //          << " Camera at ("
                //          << viewerCam.position.x 
                //          << ", "
                //          << viewerCam.position.y 
                //          << ", "
                //          << viewerCam.position.z 
                //          << ")" 
                //          << std::endl;
            }
        }
    }
    if (!foundViewer)
    {
        std::cerr << "[Renderer] Warning: No player entity found for playerIndex="
                  << playerIndex 
                  << ", using default FlyingCamera" 
                  << std::endl;
    }
    glm::mat4 view = viewerCam.GetViewMatrix();
    float aspectRatio = static_cast<float>(viewportWidth) / static_cast<float>(viewportHeight);
    glm::mat4 projection(1.0f);
    if (simState.isPerspective)
    {
        projection = glm::perspective(glm::radians(45.0f), aspectRatio, 0.1f, 100.0f);
    }
    else
    {
        projection = glm::ortho(-2.0f * aspectRatio, 2.0f * aspectRatio, -1.5f, 1.5f, 0.1f, 100.0f);
    }
    GLint projLoc = glGetUniformLocation(renderConfig.shaderProgram, "projection");
    GLint viewLoc = glGetUniformLocation(renderConfig.shaderProgram, "view");
    GLint lightDirLoc = glGetUniformLocation(renderConfig.shaderProgram, "uLightDir");
    glUseProgram(renderConfig.shaderProgram);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniform3f(lightDirLoc, -0.5f, -1.0f, -0.3f);
    size_t drawnCount = 0;
    for (Entity entity : entities)
    {
        if (entity == viewerEntity)
        {
            continue;
        }
        if (!ecs.StorageHasComponent<PositionComponent>(entity) 
         || !ecs.StorageHasComponent<MeshComponent>(entity))
        {
            continue;
        }
        if (ecs.StorageHasComponent<PlayerComponent>(entity)
         && !simState.splitScreenEnabled) 
        {
            continue;
        }
        const auto& posComp = ecs.GetStorageComponent<PositionComponent>(entity);
        const auto& meshComp = ecs.GetStorageComponent<MeshComponent>(entity);
        GLuint texID = ResolveEntityRenderTexture(entity, renderConfig.defaultTexture);
        DrawMeshInstance(meshComp, posComp, renderConfig.shaderProgram, texID);
        ++drawnCount;
    }
    //std::cout << "[Renderer] Viewport Player" 
    //          << (playerIndex + 1)
    //          << " rendered " 
    //          << drawnCount 
    //          << " mesh instances" 
    //          << std::endl;
}

inline void RenderGameFrame(
    const GameSimulationState& sim, 
    const RenderConfig& cfg) 
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    const int activePlayers = sim.splitScreenEnabled 
                                    ? 2 
                                    : 1;
    for (int i = 0; i < activePlayers; ++i) 
    {
        RenderPlayerViewport(i, activePlayers, sim, cfg);
    }
    glViewport(0, 0, static_cast<int>(cfg.windowWidth), static_cast<int>(cfg.windowHeight));
}