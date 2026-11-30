#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

struct FlyingCamera 
{
    glm::vec3 position
    { 
        0.0f, 
        1.0f, 
        5.0f 
    };
    float yaw = -90.0f;
    float pitch = 0.0f;
    float moveSpeed = 5.0f;
    float worldUpY = 1.0f;

    glm::vec3 GetFront() const 
    {
        glm::vec3 dir;
        dir.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        dir.y = sin(glm::radians(pitch));
        dir.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        return glm::normalize(dir);
    }

    glm::vec3 GetRight() const 
    {
        glm::vec3 worldUp(0.0f, worldUpY, 0.0f);
        return glm::normalize(glm::cross(GetFront(), worldUp));
    }

    glm::vec3 GetUp() const 
    {
        return glm::normalize(glm::cross(GetRight(), GetFront()));
    }

    void ApplyLook(
        float deltaYaw, 
        float deltaPitch) 
    {
        yaw += deltaYaw;
        pitch = std::clamp(pitch + deltaPitch, -89.0f, 89.0f);
    }

    void ApplyMove(
        float forward, 
        float right, 
        float up, 
        float deltaTime) 
    {
        glm::vec3 frontVec = GetFront();
        glm::vec3 rightVec = GetRight();
        glm::vec3 worldUp(0.0f, worldUpY, 0.0f);

        glm::vec3 velocity(0.0f);
        velocity += frontVec * forward;
        velocity += rightVec * right;
        velocity += worldUp * up;

        if (glm::length(velocity) > 0.0001f) 
        {
            velocity = glm::normalize(velocity) * moveSpeed;
        }
        position += velocity * deltaTime;
    }

    glm::mat4 GetViewMatrix() const 
    {
        glm::vec3 front = GetFront();
        glm::vec3 worldUp(0.0f, worldUpY, 0.0f);
        return glm::lookAt(position, position + front, worldUp);
    }
};