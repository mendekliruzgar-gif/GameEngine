#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <iostream>
#include <vector>
#include "../Core/Camera.h"
#include "../Core/Components.h"
#include "../Core/ECS.h"
#include "../Input/InputSystem.h"
#include "../Scene/Scene.h"

struct GameSimulationState 
{
    std::vector<SceneData> scenes;
    size_t activeSceneIndex = 0;
    bool splitScreenEnabled = false;
    bool isPerspective = true;
    GLuint defaultTexture = 0;
};

inline void SwitchToScene(
    GameSimulationState& simState, 
    size_t newIndex) 
{
    if (simState.scenes.empty()) 
    {
        std::cerr << "[GameLogic] Warning: SwitchToScene called with no loaded scenes" 
                  << std::endl;
        return;
    }
    size_t prevIndex = simState.activeSceneIndex;
    simState.activeSceneIndex = newIndex % simState.scenes.size();
    const SceneData& targetScene = simState.scenes[simState.activeSceneIndex];
    std::cout << "[GameLogic] Switching scene: index " 
              << prevIndex
              << " to " 
              << simState.activeSceneIndex
              << " ('" 
              << targetScene.name
              << "')" 
              << std::endl;
    InstantiateEntities(targetScene, simState.defaultTexture);
    std::cout << "[GameLogic] Scene Switched to '"
              << targetScene.name
              << "' (index "
              << simState.activeSceneIndex
              << ")"
              << std::endl;
}

inline void UpdatePlayerMovementSystem(
    const FrameInput& input,
    bool splitScreenEnabled,
    float deltaTime)
{
    if (deltaTime <= 0.0f)
    {
        std::cerr << "[GameLogic] Warning: UpdatePlayerMovementSystem skipped due to deltaTime="
                  << deltaTime 
                  << std::endl;
        return;
    }
    EntityManager& ecs = EntityManager::GetEntityManager();
    const auto& entities = ecs.GetAllEntities();
    size_t updatedPlayers = 0;
    for (Entity entity : entities)
    {
        if (!ecs.StorageHasComponent<PlayerComponent>(entity))
        {
            continue;
        }
        if (!ecs.StorageHasComponent<PositionComponent>(entity))
        {
            std::cerr << "[GameLogic] Warning: Entity " 
                      << entity
                      << " has PlayerComponent but lacks PositionComponent" 
                      << std::endl;
            continue;
        }
        auto& playerComp = ecs.GetStorageComponent<PlayerComponent>(entity);
        auto& posComp = ecs.GetStorageComponent<PositionComponent>(entity);
        if (playerComp.playerIndex == 1 
         && !splitScreenEnabled)
        {
            continue;
        }
        const PlayerInput& pInput = (playerComp.playerIndex == 0) 
                                        ? input.p1 
                                        : input.p2;
        FlyingCamera cam;
        cam.position = posComp.position;
        cam.yaw = playerComp.yaw;
        cam.pitch = playerComp.pitch;
        cam.moveSpeed = playerComp.moveSpeed;
        cam.ApplyLook(pInput.lookYaw, pInput.lookPitch);
        cam.ApplyMove(pInput.moveForward, pInput.moveRight, pInput.moveUp, deltaTime);
        posComp.position = cam.position;
        posComp.rotationDeg = glm::vec3(-cam.pitch, -cam.yaw - 90.0f + 180.0f, 0.0f);
        playerComp.yaw = cam.yaw;
        playerComp.pitch = cam.pitch;
        ++updatedPlayers;
    }
}

inline void UpdateSimulation(
    GameSimulationState& simState, 
    const FrameInput& input, 
    float deltaTime) 
{
    if (input.toggleMultiplayer) 
    {
        simState.splitScreenEnabled = !simState.splitScreenEnabled;
        std::cout << "[GameLogic] Split-screen: " 
                  << (simState.splitScreenEnabled 
                        ? "ON" 
                        : "OFF")
                  << std::endl;
    }
    if (input.toggleProjection) 
    {
        simState.isPerspective = !simState.isPerspective;
        std::cout << "[GameLogic] Projection: "
                  << (simState.isPerspective 
                        ? "Perspective" 
                        : "Orthographic")
                  << std::endl;
    }
    if (input.nextScene) 
    {
        if (simState.scenes.empty())
        {
            std::cerr << "[GameLogic] Warning: nextScene requested, but scenes vector is empty"
                      << std::endl;
        }
        else
        {
            std::cout << "[GameLogic] Advancing to next scene" 
                      << std::endl;
            SwitchToScene(simState, simState.activeSceneIndex + 1);
        }
    }
    if (input.prevScene) 
    {
        if (simState.scenes.empty())
        {
            std::cerr << "[GameLogic] Warning: prevScene requested, but scenes vector is empty"
                      << std::endl;
        }
        else
        {
            size_t prevIdx = (simState.activeSceneIndex == 0)
                                    ? (simState.scenes.size() - 1)
                                    : (simState.activeSceneIndex - 1);
            std::cout << "[GameLogic] Stepping back to previous scene (index "
                      << prevIdx 
                      << ")" 
                      << std::endl;
            SwitchToScene(simState, prevIdx);
        }
    }
    UpdatePlayerMovementSystem(input, simState.splitScreenEnabled, deltaTime);
}