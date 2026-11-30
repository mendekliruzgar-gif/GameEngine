#pragma once

#include <glfw3.h>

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

inline bool IsJustPressed(
    GLFWwindow* window,
    int key, 
    bool& prevState) 
{
    bool curr = (glfwGetKey(window, key) == GLFW_PRESS);
    bool pressedEdge = (curr && !prevState);
    prevState = curr;
    return pressedEdge;
}

inline FrameInput PollFrameInput(
    GLFWwindow* window,
    InputEdgeState& edge,
    bool splitScreenActive) 
{
    FrameInput out{};

    out.quit = (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS);
    out.toggleMultiplayer = IsJustPressed(window, GLFW_KEY_M, edge.mPrev);
    out.nextScene = IsJustPressed(window, GLFW_KEY_TAB, edge.tabPrev)
                 || IsJustPressed(window, GLFW_KEY_KP_3, edge.numpad3Prev);
    out.prevScene = IsJustPressed(window, GLFW_KEY_KP_1, edge.numpad1Prev);
    out.toggleProjection = IsJustPressed(window, GLFW_KEY_SPACE, edge.spacePrev);

    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    if (edge.firstMouse)
    {
        edge.lastMouseX = mouseX;
        edge.lastMouseY = mouseY;
        edge.firstMouse = false;
    }
    const double mouseSensitivity = 0.12;
    out.p1.lookYaw += static_cast<float>((mouseX - edge.lastMouseX) * mouseSensitivity);
    out.p1.lookPitch += static_cast<float>((edge.lastMouseY - mouseY) * mouseSensitivity);
    edge.lastMouseX = mouseX;
    edge.lastMouseY = mouseY;

    const float keyLookStep = 1.5f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) 
    {
        out.p1.moveForward += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) 
    {
        out.p1.moveForward -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) 
    {
        out.p1.moveRight += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) 
    {
        out.p1.moveRight -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) 
    {
        out.p1.moveUp += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) 
    {
        out.p1.moveUp -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) 
    {
        out.p1.lookYaw += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) 
    {
        out.p1.lookYaw -= keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) 
    {
        out.p1.lookPitch += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) 
    {
        out.p1.lookPitch -= keyLookStep;
    }
    if (!splitScreenActive) 
    {
		return out;
	}
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        out.p2.moveForward += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        out.p2.moveForward -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        out.p2.moveRight += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        out.p2.moveRight -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_7) == GLFW_PRESS)
    {
        out.p2.moveUp += 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_9) == GLFW_PRESS)
    {
        out.p2.moveUp -= 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_6) == GLFW_PRESS)
    {
        out.p2.lookYaw += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_4) == GLFW_PRESS)
    {
        out.p2.lookYaw -= keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_8) == GLFW_PRESS)
    {
        out.p2.lookPitch += keyLookStep;
    }
    if (glfwGetKey(window, GLFW_KEY_KP_5) == GLFW_PRESS)
    {
        out.p2.lookPitch -= keyLookStep;
    }
    return out;
}