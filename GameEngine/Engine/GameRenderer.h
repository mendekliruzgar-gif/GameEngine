#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "GameLogic.h"
#include "../Assets/ObjLoader/ObjLoader.hpp"
#include <iostream>

struct RenderConfig 
{
    GLuint shaderProgram = 0;
    GLuint defaultTexture = 0;
    unsigned int windowWidth = 800;
    unsigned int windowHeight = 600;
};

inline void DrawMeshInstance(
    const std::string& modelPath,
    const glm::vec3& pos,
    const glm::vec3& scale,
    const glm::vec3& rotationDeg,
    const glm::vec3& color,
    GLuint shaderProgram,
    GLuint textureID)
{
    Mesh& mesh = ObjLoader::LoadModel(modelPath);
    if (!mesh.isLoaded || mesh.VAO == 0) {
        std::cerr << "[Render] Mesh not loaded: "
                  << modelPath
                  << std::endl;
        return;
    }

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint objColorLoc = glGetUniformLocation(shaderProgram, "uColor");

    glm::mat4 model(1.0f);
    model = glm::translate(model, pos);
    model = glm::scale(model, scale);
    model = glm::rotate(model, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));

    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(objColorLoc, color.r, color.g, color.b);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(glGetUniformLocation(shaderProgram, "texture1"), 0);

    glBindVertexArray(mesh.VAO);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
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
        return;
    }

    int viewportX = 0;
    int viewportY = 0;
    int viewportWidth = static_cast<int>(renderConfig.windowWidth);
    int viewportHeight = static_cast<int>(renderConfig.windowHeight);

    if (activePlayers == 2) 
    {
        viewportHeight = static_cast<int>(renderConfig.windowHeight) / 2;
        viewportY = (playerIndex == 0) 
                    ? viewportHeight 
                    : 0;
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

    const PlayerState& viewer = (playerIndex == 0) 
                                    ? simState.player1 
                                    : simState.player2;

    glm::mat4 view = viewer.camera.GetViewMatrix();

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

    if (simState.scenes.empty()) 
    {
        return;
    }

    const SceneData& scene = simState.scenes[simState.activeSceneIndex];

    for (const auto& obj : scene.objects)
    {
        DrawMeshInstance(obj.modelPath, obj.position, obj.scale, obj.rotationDeg, obj.color, renderConfig.shaderProgram, renderConfig.defaultTexture);
    }

    if (!simState.splitScreenEnabled) 
    {
        return;
    }

    if (playerIndex == 0)
    {
        glm::vec3 p2Rot(simState.player2.camera.pitch, -simState.player2.camera.yaw - 90.0f, 0.0f);
        DrawMeshInstance(simState.player2.avatarModel, simState.player2.camera.position, simState.player2.avatarScale, p2Rot + glm::vec3(0.0f, 180.0f, 0.0f), simState.player2.avatarColor, renderConfig.shaderProgram, renderConfig.defaultTexture);
    }
    else
    {
        glm::vec3 p1Rot(simState.player1.camera.pitch, -simState.player1.camera.yaw - 90.0f, 0.0f);
        DrawMeshInstance(simState.player1.avatarModel, simState.player1.camera.position, simState.player1.avatarScale, p1Rot + glm::vec3(0.0f, 180.0f, 0.0f), simState.player1.avatarColor, renderConfig.shaderProgram, renderConfig.defaultTexture);
    }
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