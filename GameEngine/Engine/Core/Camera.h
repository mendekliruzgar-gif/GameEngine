#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

struct FlyingCamera 
{
    glm::vec3 position { 0.0f, 1.0f, 5.0f };
    float yaw = -90.0f;
    float pitch = 0.0f;
    float moveSpeed = 5.0f;
    float worldUpY = 1.0f;

    glm::vec3 GetFront() 
    const
    {
        const float yawRad = glm::radians(yaw);
        const float pitchRad = glm::radians(pitch);
        const float cosPitch = std::cos(pitchRad);
        glm::vec3 dir;
        dir.x = std::cos(yawRad) * cosPitch;
        dir.y = std::sin(pitchRad);
        dir.z = std::sin(yawRad) * cosPitch;
        return glm::normalize(dir);
    }

    glm::vec3 GetRight(
        const glm::vec3& front)
    const 
    {
        glm::vec3 worldUp(0.0f, worldUpY, 0.0f);
        return glm::normalize(glm::cross(front, worldUp));
    }

    glm::vec3 GetRight() 
    const
    {
        return GetRight(GetFront());
    }

    glm::vec3 GetUp() 
    const 
    {
        glm::vec3 front = GetFront();
        glm::vec3 right = GetRight(front);
        return glm::normalize(glm::cross(right, front));
    }

    void ApplyLook(
        float deltaYaw, 
        float deltaPitch) 
    {
        if (deltaYaw == 0.0f 
         && deltaPitch == 0.0f)
        {
            return;
        }
        float prevYaw = yaw;
        float prevPitch = pitch;
        yaw += deltaYaw;
        pitch = std::clamp(pitch + deltaPitch, -89.0f, 89.0f);
        //std::cout << "[Camera] ApplyLook: yaw " 
        //          << prevYaw 
        //          << " -> " 
        //          << yaw
        //          << ", pitch " 
        //          << prevPitch 
        //          << " -> " 
        //          << pitch
        //          << " (dYaw=" 
        //          << deltaYaw 
        //          << ", dPitch=" 
        //          << deltaPitch 
        //          << ")" 
        //          << std::endl;
    }

    void ApplyMove(
        float forward, 
        float right, 
        float up, 
        float deltaTime) 
    {
        if (forward == 0.0f 
         && right == 0.0f 
         && up == 0.0f)
        {
            return;
        }
        if (deltaTime <= 0.0f)
        {
            std::cerr << "[Camera] Warning: ApplyMove called with non-positive deltaTime: "
                      << deltaTime 
                      << std::endl;
            return;
        }
        glm::vec3 frontVec = GetFront();
        glm::vec3 rightVec = GetRight(frontVec);
        glm::vec3 worldUp(0.0f, worldUpY, 0.0f);
        glm::vec3 velocity(0.0f);
        velocity += frontVec * forward;
        velocity += rightVec * right;
        velocity += worldUp * up;
        float lenSq = glm::dot(velocity, velocity);
        if (lenSq > 0.00000001f)
        {
            velocity = (velocity / std::sqrt(lenSq)) * moveSpeed;
            glm::vec3 prevPos = position;
            position += velocity * deltaTime;
            //std::cout << "[Camera] ApplyMove: pos (" 
            //          << prevPos.x 
            //          << ", " 
            //          << prevPos.y 
            //          << ", " 
            //          << prevPos.z 
            //          << ") -> ("
            //          << position.x 
            //          << ", " 
            //          << position.y 
            //          << ", " 
            //          << position.z 
            //          << ") | delta time = " 
            //          << deltaTime 
            //          << std::endl;
        }
        else
        {
            std::cerr << "[Camera] Warning: ApplyMove velocity length near zero despite non-zero inputs" 
                      << std::endl;
        }
    }

    glm::mat4 GetViewMatrix()
    const 
    {
        glm::vec3 front = GetFront();
        glm::vec3 worldUp(0.0f, worldUpY, 0.0f);
        return glm::lookAt(position, position + front, worldUp);
    }
};