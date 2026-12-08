#pragma once

#include <glfw3.h>
#include <iostream>

struct PlayerInput 
{
    float moveForward = 0.0f;
    float moveRight = 0.0f;
    float moveUp = 0.0f;
    float lookYaw = 0.0f;
    float lookPitch = 0.0f;
};

struct FrameInput 
{
    PlayerInput p1;
    PlayerInput p2;
    bool toggleMultiplayer = false;
    bool nextScene = false;
    bool prevScene = false;
    bool toggleProjection = false;
    bool quit = false;
};

struct InputEdgeState 
{
    bool mPrev = false;
    bool tabPrev = false;
    bool numpad3Prev = false;
    bool numpad1Prev = false;
    bool spacePrev = false;
    bool firstMouse = true;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
};

inline bool IsKeyPressedNow(GLFWwindow* window, int key, const char* keyLabel)
{
    if (!window)
    {
        std::cerr << "[InputSystem] ERROR: IsKeyPressedNow called with null GLFWwindow for key '"
                  << keyLabel 
                  << "'" 
                  << std::endl;
        return false;
    }
    return glfwGetKey(window, key) == GLFW_PRESS;
}

inline bool IsJustPressed(
    GLFWwindow* window,
    int key, 
    bool& prevState,
    const char* keyLabel)
{
    if (!window)
    {
        std::cerr << "[InputSystem] ERROR: IsJustPressed called with null GLFWwindow for key '"
                  << keyLabel 
                  << "'" 
                  << std::endl;
        return false;
    }
    bool curr = (glfwGetKey(window, key) == GLFW_PRESS);
    bool pressedEdge = (curr && !prevState);
    if (pressedEdge)
    {
        std::cout << "[InputSystem] Edge press detected on key '" 
                  << keyLabel
                  << "' (glfwKey=" 
                  << key 
                  << ")" 
                  << std::endl;
    }
    prevState = curr;
    return pressedEdge;
}

inline void PollMouseLook(
    GLFWwindow* window,
    InputEdgeState& edge,
    PlayerInput& outP1,
    double sensitivity = 0.12)
{
    if (!window)
    {
        std::cerr << "[InputSystem] ERROR: PollMouseLook called with null GLFWwindow"
                  << std::endl;
        return;
    }
    double mouseX = 0.0;
    double mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    if (edge.firstMouse)
    {
        edge.lastMouseX = mouseX;
        edge.lastMouseY = mouseY;
        edge.firstMouse = false;
        std::cout << "[InputSystem] Initialized cursor reference at ("
                  << mouseX 
                  << ", " 
                  << mouseY 
                  << ")" 
                  << std::endl;
        return;
    }
    double deltaX = mouseX - edge.lastMouseX;
    double deltaY = edge.lastMouseY - mouseY;
    edge.lastMouseX = mouseX;
    edge.lastMouseY = mouseY;
    if (deltaX != 0.0 
     || deltaY != 0.0)
    {
        float yawDelta = static_cast<float>(deltaX * sensitivity);
        float pitchDelta = static_cast<float>(deltaY * sensitivity);
        outP1.lookYaw += yawDelta;
        outP1.lookPitch += pitchDelta;
        //std::cout << "[InputSystem] Mouse look delta -> yaw+=" 
        //          << yawDelta
        //          << ", pitch+=" 
        //          << pitchDelta
        //          << " (cursor=" 
        //          << mouseX 
        //          << ", " 
        //          << mouseY 
        //          << ")" 
        //          << std::endl;
    }
}

inline void PollPlayer1Keyboard(GLFWwindow * window, PlayerInput & outP1, float keyLookStep)
{
    if (glfwGetKey(window, GLFW_KEY_W))
    {
        outP1.moveForward += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_S))
    {
        outP1.moveForward -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_D))
    {
        outP1.moveRight += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_A))
    {
        outP1.moveRight -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_E))
    {
        outP1.moveUp += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_Q))
    {
        outP1.moveUp -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_L))
    {
        outP1.lookYaw += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_J))
    {
        outP1.lookYaw -= keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_I))
    {
        outP1.lookPitch += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_K))
    {
        outP1.lookPitch -= keyLookStep;
    }
    //if (outP1.moveForward != 0.0f 
    // || outP1.moveRight != 0.0f 
    // || outP1.moveUp != 0.0f 
    // || outP1.lookYaw != 0.0f 
    // || outP1.lookPitch != 0.0f)
    //{
    //    std::cout << "[InputSystem] P1 keyboard state -> fwd=" 
    //              << outP1.moveForward
    //              << ", right=" 
    //              << outP1.moveRight
    //              << ", up=" 
    //              << outP1.moveUp
    //              << ", yaw=" 
    //              << outP1.lookYaw
    //              << ", pitch=" 
    //              << outP1.lookPitch 
    //              << std::endl;
    //}
}

inline void PollPlayer2Keyboard(GLFWwindow* window, PlayerInput& outP2, float keyLookStep)
{
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        outP2.moveForward += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        outP2.moveForward -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        outP2.moveRight += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        outP2.moveRight -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_7) == GLFW_PRESS)
    {
        outP2.moveUp += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_9) == GLFW_PRESS)
    {
        outP2.moveUp -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_6) == GLFW_PRESS)
    {
        outP2.lookYaw += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_4) == GLFW_PRESS)
    {
        outP2.lookYaw -= keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_8) == GLFW_PRESS)
    {
        outP2.lookPitch += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_5) == GLFW_PRESS)
    {
        outP2.lookPitch -= keyLookStep;
    }
    //if (outP2.moveForward != 0.0f 
    // || outP2.moveRight != 0.0f 
    // || outP2.moveUp != 0.0f
    // || outP2.lookYaw != 0.0f 
    // || outP2.lookPitch != 0.0f)
    //{
    //    std::cout << "[InputSystem] P2 keyboard state -> fwd=" 
    //              << outP2.moveForward
    //              << ", right=" 
    //              << outP2.moveRight
    //              << ", up=" 
    //              << outP2.moveUp
    //              << ", yaw=" 
    //              << outP2.lookYaw
    //              << ", pitch=" 
    //              << outP2.lookPitch 
    //              << std::endl;
    //}
}

inline FrameInput PollFrameInput(
    GLFWwindow* window,
    InputEdgeState& edge,
    bool splitScreenActive)
{
    FrameInput out{};
    if (!window)
    {
        std::cerr << "[InputSystem] ERROR: PollFrameInput called with null GLFWwindow"
            << std::endl;
        return out;
    }
    out.quit = IsKeyPressedNow(window, GLFW_KEY_ESCAPE, "ESCAPE");
    if (out.quit)
    {
        std::cout << "[InputSystem] Quit requested via ESCAPE"
            << std::endl;
    }
    out.toggleMultiplayer = IsJustPressed(window, GLFW_KEY_M, edge.mPrev, "M");
    out.nextScene = IsJustPressed(window, GLFW_KEY_TAB, edge.tabPrev, "TAB")
        || IsJustPressed(window, GLFW_KEY_KP_3, edge.numpad3Prev, "KP_3");
    out.prevScene = IsJustPressed(window, GLFW_KEY_KP_1, edge.numpad1Prev, "KP_1");
    out.toggleProjection = IsJustPressed(window, GLFW_KEY_SPACE, edge.spacePrev, "SPACE");
    PollMouseLook(window, edge, out.p1);
    const float keyLookStep = 1.5f;
    PollPlayer1Keyboard(window, out.p1, keyLookStep);
    if (!splitScreenActive)
    {
        return out;
    }
    PollPlayer2Keyboard(window, out.p2, keyLookStep);
    return out;
}