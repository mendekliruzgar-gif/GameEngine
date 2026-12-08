#pragma once

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include "Scene.h"

class SceneParser
{
public:
    static std::string ResolveScenePath(
        const std::string& rawPath)
    {
        const std::string expectedFolder = "Assets/Scenes/";
        const std::string expectedExt = ".scene";
        if (rawPath.empty())
        {
            std::cerr << "[SceneParser] Warning: ResolveScenePath received empty path"
                << std::endl;
            return "";
        }
        std::string resolved = rawPath;
        for (char& character : resolved)
        {
            if (character == '\\')
            {
                character = '/';
            }
        }
        size_t lastSlash = resolved.find_last_of('/');
        if (lastSlash == std::string::npos)
        {
            resolved = expectedFolder + resolved;
        }
        size_t currentSlash = resolved.find_last_of("/");
        size_t dotPos = resolved.find_last_of('.');
        if (dotPos == std::string::npos
            || (currentSlash != std::string::npos
                && dotPos < currentSlash))
        {
            resolved += expectedExt;
        }
        std::cout << "[SceneParser] Resolved scene path: '"
            << rawPath
            << "': '"
            << resolved
            << "'"
            << std::endl;
        return resolved;
    }

    static bool ParseSceneFile(
        const std::string& rawFilePath,
        SceneData& outScene)
    {
        std::string filePath = ResolveScenePath(rawFilePath);
        if (filePath.empty())
        {
            std::cerr << "[SceneParser] ERROR: Cannot parse scene with empty path"
                << std::endl;
            return false;
        }
        std::ifstream file(filePath);
        if (!file.is_open())
        {
            std::cerr << "[SceneParser] ERROR: Failed to open scene file: "
                << filePath
                << std::endl;
            return false;
        }
        std::cout << "[SceneParser] Parsing scene file: "
            << filePath
            << std::endl;
        SceneData parsedScene{};
        std::string line;
        int lineNumber = 0;
        bool inEntityBlock = false;
        EntityBlueprint currentEntity{};
        while (std::getline(file, line))
        {
            ++lineNumber;
            if (!line.empty()
                && line.back() == '\r')
            {
                line.pop_back();
            }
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
                else
                {
                    std::cout << "[SceneParser] Scene name: "
                        << parsedScene.name
                        << std::endl;
                }
            }
            else if (keyword == "GOAL")
            {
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
                else
                {
                    std::cout << "[SceneParser] Goal position: ("
                        << parsedScene.goalPos.x
                        << ", "
                        << parsedScene.goalPos.y
                        << ", "
                        << parsedScene.goalPos.z
                        << ")"
                        << std::endl;
                }
            }
            else if (keyword == "ENTITY")
            {
                if (inEntityBlock)
                {
                    std::cerr << "[SceneParser] Warning: ENTITY without END_ENTITY at line "
                        << lineNumber
                        << " in "
                        << filePath
                        << std::endl;
                }
                inEntityBlock = true;
                currentEntity = EntityBlueprint{};
            }
            else if (keyword == "END_ENTITY")
            {
                if (inEntityBlock)
                {
                    parsedScene.blueprints.push_back(std::move(currentEntity));
                    inEntityBlock = false;
                }
                else
                {
                    std::cerr << "[SceneParser] Warning: unexpected END_ENTITY at line "
                        << lineNumber
                        << " in "
                        << filePath
                        << std::endl;
                }
            }
            else if (inEntityBlock)
            {
                if (keyword == "TAG")
                {
                    TagComponent tag{};
                    std::getline(iss >> std::ws, tag.name);
                    if (tag.name.empty())
                    {
                        std::cerr << "[SceneParser] Warning: Empty TAG value at line "
                            << lineNumber
                            << " in '"
                            << filePath
                            << "'"
                            << std::endl;
                    }
                    currentEntity.tag = tag;
                }
                else if (keyword == "POSITION")
                {
                    PositionComponent pos{};
                    if (iss >>
                        pos.position.x >>
                        pos.position.y >>
                        pos.position.z)
                    {
                        iss >>
                            pos.rotationDeg.x >>
                            pos.rotationDeg.y >>
                            pos.rotationDeg.z >>
                            pos.scale.x >>
                            pos.scale.y >>
                            pos.scale.z;
                        currentEntity.position = pos;
                    }
                    else
                    {
                        std::cerr << "[SceneParser] Warning: invalid POSITION at line "
                            << lineNumber
                            << " in "
                            << filePath
                            << std::endl;
                    }
                }
                else if (keyword == "MESH")
                {
                    MeshComponent mesh{};
                    if (iss >>
                        mesh.modelPath)
                    {
                        iss >>
                            mesh.color.r >>
                            mesh.color.g >>
                            mesh.color.b;
                        currentEntity.mesh = mesh;
                    }
                    else
                    {
                        std::cerr << "[SceneParser] Warning: invalid MESH at line "
                            << lineNumber
                            << " in "
                            << filePath
                            << std::endl;
                    }
                }
                else if (keyword == "TEXTURE")
                {
                    TextureComponent tex{};
                    if (iss >>
                        tex.texturePath)
                    {
                        currentEntity.texture = tex;
                    }
                    else
                    {
                        std::cerr << "[SceneParser] Warning: invalid TEXTURE at line "
                            << lineNumber
                            << " in "
                            << filePath
                            << std::endl;
                    }
                }
                else if (keyword == "PLAYER")
                {
                    PlayerComponent player{};
                    if (iss >>
                        player.playerIndex)
                    {
                        iss >>
                            player.yaw >>
                            player.pitch >>
                            player.moveSpeed;
                        currentEntity.player = player;
                    }
                    else
                    {
                        std::cerr << "[SceneParser] Warning: invalid PLAYER data at line "
                            << lineNumber
                            << " in "
                            << filePath
                            << std::endl;
                    }
                }
                else
                {
                    std::cerr << "[SceneParser] Warning: unknown entity property '"
                        << keyword
                        << "' at line "
                        << lineNumber
                        << " in "
                        << filePath
                        << std::endl;
                }
            }
            else
            {
                std::cerr << "[SceneParser] Warning: Property '"
                    << keyword
                    << "' found outside ENTITY block at line "
                    << lineNumber
                    << " in '"
                    << filePath
                    << "'"
                    << std::endl;
            }
        }
        if (inEntityBlock)
        {
            std::cerr << "[SceneParser] Warning: reached inside unclosed ENTITY block in '"
                << filePath
                << "'"
                << std::endl;
        }
        std::cout << "[SceneParser] Finished parsing '"
            << filePath
            << "' with "
            << parsedScene.blueprints.size()
            << " entity blueprints"
            << std::endl;
        outScene = std::move(parsedScene);
        return true;
    }

    static bool SaveSceneFile(
        const std::string& rawFilePath,
        const SceneData& sceneMeta)
    {
        std::string filePath = ResolveScenePath(rawFilePath);
        if (filePath.empty())
        {
            std::cerr << "[SceneParser] ERROR: Cannot save scene with empty path"
                << std::endl;
            return false;
        }
        std::ofstream file(filePath);
        if (!file.is_open())
        {
            std::cerr << "[SceneParser] Failed to write scene file: "
                << filePath
                << std::endl;
            return false;
        }
        std::cout << "[SceneParser] Saving scene file: "
            << filePath
            << std::endl;
        file << "SCENE_NAME "
            << sceneMeta.name
            << "\n";
        file << "GOAL "
            << sceneMeta.goalPos.x
            << " "
            << sceneMeta.goalPos.y
            << " "
            << sceneMeta.goalPos.z
            << "\n\n";
        EntityManager& ecs = EntityManager::GetEntityManager();
        for (Entity entity : ecs.GetAllEntities())
        {
            file << "ENTITY\n";
            if (ecs.StorageHasComponent<TagComponent>(entity))
            {
                const auto& tag = ecs.GetStorageComponent<TagComponent>(entity);
                file << "TAG "
                    << tag.name
                    << "\n";
            }
            if (ecs.StorageHasComponent<PositionComponent>(entity))
            {
                const auto& pos = ecs.GetStorageComponent<PositionComponent>(entity);
                file << "POSITION "
                    << pos.position.x
                    << " "
                    << pos.position.y
                    << " "
                    << pos.position.z
                    << " "
                    << pos.rotationDeg.x
                    << " "
                    << pos.rotationDeg.y
                    << " "
                    << pos.rotationDeg.z
                    << " "
                    << pos.scale.x
                    << " "
                    << pos.scale.y
                    << " "
                    << pos.scale.z
                    << "\n";
            }
            if (ecs.StorageHasComponent<MeshComponent>(entity))
            {
                const auto& mesh = ecs.GetStorageComponent<MeshComponent>(entity);
                file << "MESH "
                    << mesh.modelPath
                    << " "
                    << mesh.color.r
                    << " "
                    << mesh.color.g
                    << " "
                    << mesh.color.b
                    << "\n";
            }
            if (ecs.StorageHasComponent<TextureComponent>(entity))
            {
                const auto& tex = ecs.GetStorageComponent<TextureComponent>(entity);
                if (!tex.texturePath.empty())
                {
                    file << "TEXTURE "
                        << tex.texturePath
                        << "\n";
                }
            }
            if (ecs.StorageHasComponent<PlayerComponent>(entity))
            {
                const auto& player = ecs.GetStorageComponent<PlayerComponent>(entity);
                file << "PLAYER "
                    << player.playerIndex
                    << " "
                    << player.yaw
                    << " "
                    << player.pitch
                    << " "
                    << player.moveSpeed
                    << "\n";
            }
            file << "END_ENTITY\n\n";
        }
        std::cout << "[SceneParser] Saved "
            << ecs.GetAllEntities().size()
            << " entities to: "
            << filePath
            << std::endl;
        return true;
    }
};