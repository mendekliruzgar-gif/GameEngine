#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

struct Mesh;

struct PositionComponent
{
    glm::vec3 position{ 0.0f };
    glm::vec3 rotationDeg{ 0.0f };
    glm::vec3 scale{ 1.0f };
};

struct MeshComponent
{
    std::string modelPath;
    glm::vec3 color{ 1.0f };
    const Mesh* cachedMesh = nullptr;
};

struct TextureComponent
{
    std::string texturePath;
    GLuint textureID = 0;
};

struct PlayerComponent
{
    int playerIndex = 0;
    float yaw = -90.0f;
    float pitch = 0.0f;
    float moveSpeed = 5.0f;
};

struct TagComponent
{
    std::string name = "Entity";
};