#pragma once

#include "Camera.h"
#include "InputSystem.h"
#include "Scene.h"
#include <iostream>
#include <vector>

struct PlayerState 
{
    FlyingCamera camera;
    glm::vec3 avatarScale
    { 
        0.35f, 
        0.35f, 
        0.35f 
    };
    glm::vec3 avatarColor
    { 
        1.0f, 
        1.0f, 
        1.0f 
    };
    std::string avatarModel = "Assets/Models/Monkey.obj";
};

struct GameSimulationState 
{
    std::vector<SceneData> scenes;
    size_t activeSceneIndex = 0;
    bool splitScreenEnabled = false;
    bool isPerspective = true;
    glm::vec3 activeCameraRotationDeg
    { 
        0.0f, 
       -90.0f, 
        0.0f 
    };
    PlayerState player1;
    PlayerState player2;
};

inline void TeleportPlayersToSceneStart(
    GameSimulationState& simState, 
    const SceneData& scene) 
{
    simState.player1.camera.position = scene.p1StartPos;
    simState.player1.camera.yaw = scene.p1StartYaw;
    simState.player1.camera.pitch = scene.p1StartPitch;
    simState.player1.avatarColor = glm::vec3(0.95f, 0.35f, 0.35f);

    simState.player2.camera.position = scene.p2StartPos;
    simState.player2.camera.yaw = scene.p2StartYaw;
    simState.player2.camera.pitch = scene.p2StartPitch;
    simState.player2.avatarColor = glm::vec3(0.35f, 0.65f, 1.0f);
}

inline void SwitchToScene(
    GameSimulationState& simState, 
    size_t newIndex) 
{
    if (simState.scenes.empty()) 
    {
        return;
    }
    simState.activeSceneIndex = newIndex % simState.scenes.size();
    const SceneData& scene = simState.scenes[simState.activeSceneIndex];
    TeleportPlayersToSceneStart(simState, scene);
    std::cout << "[Scene] Switched to '"
              << scene.name
              << "' (index "
              << simState.activeSceneIndex
              << ")"
              << std::endl;
}

inline void UpdateSimulation(
    GameSimulationState& simState, 
    const FrameInput& input, 
    float deltaTime) 
{
    if (input.toggleMultiplayer) 
    {
        simState.splitScreenEnabled = !simState.splitScreenEnabled;
        std::cout << "[Multiplayer] Split-screen: " 
                  << (simState.splitScreenEnabled 
                        ? "ON" 
                        : "OFF")
                  << std::endl;
    }

    if (input.toggleProjection) 
    {
        simState.isPerspective = !simState.isPerspective;
        std::cout << "[Camera] Projection: "
                  << (simState.isPerspective 
                        ? "Perspective" 
                        : "Orthographic")
                  << std::endl;
    }

    if (input.nextScene && !simState.scenes.empty()) 
    {
        SwitchToScene(simState, simState.activeSceneIndex + 1);
    }

    if (input.prevScene && !simState.scenes.empty()) 
    {
        size_t prevIdx = (simState.activeSceneIndex == 0) 
                            ? (simState.scenes.size() - 1)
                            : (simState.activeSceneIndex - 1);
        SwitchToScene(simState, prevIdx);
    }

    simState.player1.camera.ApplyLook(input.p1.lookYaw, input.p1.lookPitch);
    simState.player1.camera.ApplyMove(input.p1.moveForward, input.p1.moveRight, input.p1.moveUp, deltaTime);

    if (simState.splitScreenEnabled) 
    {
        simState.player2.camera.ApplyLook(input.p2.lookYaw, input.p2.lookPitch);
        simState.player2.camera.ApplyMove(input.p2.moveForward, input.p2.moveRight, input.p2.moveUp, deltaTime);
    }
}