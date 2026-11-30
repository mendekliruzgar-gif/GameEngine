#pragma once

#include "Scene.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

inline bool ParseSceneFile(
    const std::string& filePath, 
    SceneData& outScene) 
{
    std::ifstream file(filePath);
    if (!file.is_open()) 
    {
        std::cerr << "[SceneParser] Failed to open scene file: "
                  << filePath
                  << std::endl;
        return false;
    }

    SceneData parsedScene{};
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) 
    {
        ++lineNumber;
        if (line.empty() 
         || line[0] == '#') 
        {
            continue;
        }

        std::istringstream iss(line);
        std::string keyword;
        if (!(iss >> 
            keyword)) 
        {
            continue;
        }

        if (keyword == "SCENE_NAME") 
        {
            if (!(iss >> 
                parsedScene.name)) 
            {
                std::cerr << "[SceneParser] Invalid SCENE_NAME at line "
                          << lineNumber
                          << " in "
                          << filePath
                          << std::endl;
            }
        }
        else if (keyword == "P1_START") 
        {
            if (!(iss >> 
                parsedScene.p1StartPos.x >> 
                parsedScene.p1StartPos.y >> 
                parsedScene.p1StartPos.z >> 
                parsedScene.p1StartYaw >> 
                parsedScene.p1StartPitch)) 
            {
                std::cerr << "[SceneParser] Invalid P1_START at line "
                          << lineNumber
                          << " in "
                          << filePath
                          << std::endl;
            }
        }
        else if (keyword == "P2_START") {
            if (!(iss >> 
                parsedScene.p2StartPos.x >> 
                parsedScene.p2StartPos.y >> 
                parsedScene.p2StartPos.z >> 
                parsedScene.p2StartYaw >> 
                parsedScene.p2StartPitch)) 
            {
                std::cerr << "[SceneParser] Invalid P2_START at line "
                          << lineNumber
                          << " in "
                          << filePath
                          << std::endl;
            }
        }
        else if (keyword == "GOAL") {
            if (!(iss >> 
                parsedScene.goalPos.x >> 
                parsedScene.goalPos.y >> 
                parsedScene.goalPos.z)) 
            {
                std::cerr << "[SceneParser] Invalid GOAL at line "
                          << lineNumber
                          << " in "
                          << filePath
                          << std::endl;
            }
        }
        else if (keyword == "OBJECT") 
        {
            SceneObjectData obj{};
            if (!(iss >> 
                obj.modelPath >> 
                obj.position.x >> 
                obj.position.y >> 
                obj.position.z >> 
                obj.scale.x >> 
                obj.scale.y >> 
                obj.scale.z >> 
                obj.color.r >> 
                obj.color.g >> 
                obj.color.b)) 
            {
                std::cerr << "[SceneParser] Invalid OBJECT at line "
                          << lineNumber
                          << " in "
                          << filePath
                          << std::endl;
                continue;
            }
            parsedScene.objects.push_back(obj);
        }
    }

    outScene = parsedScene;
    return true;
}