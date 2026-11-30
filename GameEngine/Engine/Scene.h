#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

struct SceneObjectData 
{
    std::string modelPath;
    glm::vec3 position{ 0.0f };
    glm::vec3 rotationDeg{ 0.0f };
    glm::vec3 scale{ 1.0f };
    glm::vec3 color{ 1.0f };
};

struct SceneData 
{
    std::string name = "Untitled_Scene";
    glm::vec3 p1StartPos
    { 
        0.0f, 
        1.0f, 
        5.0f 
    };
    float p1StartYaw = -90.0f;
    float p1StartPitch = 0.0f;

    glm::vec3 p2StartPos
    { 
        2.0f, 
        1.0f, 
        5.0f 
    };
    float p2StartYaw = -90.0f;
    float p2StartPitch = 0.0f;

    glm::vec3 goalPos
    { 
        0.0f, 
        1.0f, 
       -5.0f 
    };
    std::vector<SceneObjectData> objects;
};