#pragma once

#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <vector>
#include <iostream>
#include "../Core/Components.h"
#include "../Core/ECS.h"
#include "../Resources/MeshManager.h"
#include "../Resources/TextureManager.h"

struct EntityBlueprint
{
    std::optional<TagComponent> tag;
    std::optional<PositionComponent> position;
    std::optional<MeshComponent> mesh;
    std::optional<TextureComponent> texture;
    std::optional<PlayerComponent> player;
};

struct SceneData 
{
    std::string name = "Untitled_Scene";
    glm::vec3 goalPos { 0.0f, 1.0f, -5.0f };
    std::vector<EntityBlueprint> blueprints;
};

inline void InstantiateEntities(
    const SceneData& scene,
    GLuint defaultTextureID)
{
    EntityManager& ecs = EntityManager::GetEntityManager();
    ecs.DestroyAllEntities();
    std::cout << "[Scene] Instantiating Entities at'" 
              << scene.name 
              << "' with " 
              << scene.blueprints.size() 
              << " components (defaultTextureID: " 
              << defaultTextureID 
              << ")"
              << std::endl;
    for (size_t i = 0; i < scene.blueprints.size(); ++i)
    {
        const auto& bp = scene.blueprints[i];
        Entity entity = ecs.CreateEntity();
        std::cout << "[Scene] Configuring blueprint [" 
                  << i 
                  << "]: Entity ID: "
                  << entity 
                  << std::endl;
        if (bp.tag.has_value())
        { 
            ecs.AddComponentToStorage(entity, bp.tag.value());
            std::cout << "[Scene] Attached TagComponent: '"
                      << bp.tag->name 
                      << "'" 
                      << std::endl;
        }
        if (bp.position.has_value()) 
        { 
            ecs.AddComponentToStorage(entity, bp.position.value());
            std::cout << "[Scene] Attached PositionComponent: pos("
                      << bp.position->position.x 
                      << ", "
                      << bp.position->position.y 
                      << ", "
                      << bp.position->position.z 
                      << ")" 
                      << std::endl;
        }
        if (bp.mesh.has_value()) 
        { 
            MeshComponent resolvedMesh = bp.mesh.value();
            if (resolvedMesh.modelPath.empty())
            {
                std::cerr << "[Scene] Warning: Entity " 
                          << entity
                          << " has MeshComponent with empty modelPath" 
                          << std::endl;
            }
            else 
            {
                const Mesh& meshRef = ObjLoader::LoadModel(resolvedMesh.modelPath);
                if (!meshRef.isLoaded 
                  || meshRef.VAO == 0)
                {
                    std::cerr << "[Scene] Warning: Failed to resolve mesh '"
                              << resolvedMesh.modelPath 
                              << "' for entity " 
                              << entity
                              << std::endl;
                    resolvedMesh.cachedMesh = nullptr;
                }
                else
                {
                    resolvedMesh.cachedMesh = &meshRef;
                    std::cout << "[Scene] Attached MeshComponent: '"
                              << resolvedMesh.modelPath 
                              << "' (VAO: "
                              << meshRef.VAO 
                              << ")" 
                              << std::endl;
                }
            }
            ecs.AddComponentToStorage(entity, resolvedMesh);
        }
        if (bp.texture.has_value()) 
        { 
            TextureComponent resolvedTex = bp.texture.value();
            resolvedTex.textureID = TextureManager::GetOrLoadTexture(resolvedTex.texturePath, defaultTextureID);
            ecs.AddComponentToStorage(entity, resolvedTex);
            std::cout << "[Scene] Attached TextureComponent: '"
                      << resolvedTex.texturePath 
                      << "' to ID: "
                      << resolvedTex.textureID 
                      << std::endl;
        }
        if (bp.player.has_value()) 
        { 
            ecs.AddComponentToStorage(entity, bp.player.value()); 
            std::cout << "[Scene] Attached PlayerComponent: playerIndex="
                      << bp.player->playerIndex 
                      << ", speed="
                      << bp.player->moveSpeed 
                      << std::endl;
        }
    }
    std::cout << "[Scene] Finished instantiation for '" 
              << scene.name
              << "'. Active entities: " 
              << ecs.GetAllEntities().size() 
              << std::endl;
    for (Entity entity : ecs.GetAllEntities())
    {
        if (ecs.StorageHasComponent<TagComponent>(entity))
        {
            std::cout << "  - Entity " 
                      << entity
                      << ": "
                      << ecs.GetStorageComponent<TagComponent>(entity).name 
                      << std::endl;
        }
        else
        {
            std::cout << "  - Entity " 
                      << entity 
                      << ": <Untagged>"
                      << std::endl;
        }
    }
    //std::cout << std::flush;
}