#pragma once

#include <cstddef>
#include <unordered_map>
#include <optional>
#include <typeinfo>
#include <vector>
#include <algorithm>
#include <iostream>

using Entity = unsigned int;

class BaseComponentStorage
{
public:
    virtual ~BaseComponentStorage() = default;
    virtual void ResetComponent(Entity entity) = 0;
    virtual void ClearAllComponents() = 0;
};

template <typename T>
class ComponentStorage : public BaseComponentStorage
{
public:
    void AddComponent(
        Entity entity, 
        const T& component)
    {
        if (entity >= components.size())
        {
            std::cout << "[ECS::Storage<" 
                      << typeid(T).name() 
                      << ">] Resizing storage from "
                      << components.size() 
                      << " to " 
                      << (entity + 1)
                      << " for entity " 
                      << entity 
                      << std::endl;
            components.resize(entity + 1);
        }
        components[entity] = component;
        std::cout << "[ECS::Storage<" 
                  << typeid(T).name() 
                  << ">] Added/updated component on entity "
                  << entity 
                  << std::endl;
    }

    void ResetComponent(
        Entity entity) 
    override
    {
        if (entity < components.size()
         && components[entity].has_value())
        {
            components[entity].reset();
            std::cout << "[ECS::Storage<" 
                      << typeid(T).name() 
                      << ">] Reset component on entity "
                      << entity 
                      << std::endl;
        }
        else
        {
            std::cerr << "[ECS::Storage<" 
                      << typeid(T).name() 
                      << ">] ResetComponent skipped or out of range for entity "
                      << entity 
                      << " (storage size: " 
                      << components.size() 
                      << ")" 
                      << std::endl;
        }
    }

    bool HasComponent(
        Entity entity)
    const
    {
        return (entity < components.size()) 
             && components[entity].has_value();
    }

    T& GetComponent(
        Entity entity)
    {
        if (!HasComponent(entity))
        {
            std::cerr << "[ECS::Storage<" 
                      << typeid(T).name() 
                      << ">] ERROR: GetComponent called on entity "
                      << entity 
                      << " without component!" 
                      << std::endl;
        }
        return components[entity].value();
    }

    const T& GetComponent(
        Entity entity) 
    const
    {
        if (!HasComponent(entity))
        {
            std::cerr << "[ECS::Storage<" 
                      << typeid(T).name() 
                      << ">] ERROR: const GetComponent called on entity "
                      << entity 
                      << " without component!" 
                      << std::endl;
        }
        return components[entity].value();
    }

    void ClearAllComponents() 
    override
    {
        std::cout << "[ECS::Storage<" 
                  << typeid(T).name() 
                  << ">] Clearing "
                  << components.size() 
                  << " component slots" 
                  << std::endl;
        components.clear();
    }

private:
    std::vector<std::optional<T>> components;
};

class EntityManager
{
public:
    static EntityManager& GetEntityManager()
    {
        static EntityManager instance;
        return instance;
    }

    Entity CreateEntity()
    {
        Entity entity;
        if (!freeList.empty())
        {
            entity = freeList.back();
            freeList.pop_back();
            std::cout << "[ECS] Reused entity ID " 
                      << entity
                      << " from freeList (remaining free: " 
                      << freeList.size() 
                      << ")" 
                      << std::endl;
        }
        else
        {
            entity = nextEntity++;
            std::cout << "[ECS] Allocated new entity ID " 
                      << entity
                      << " (nextEntity now: " 
                      << nextEntity 
                      << ")" 
                      << std::endl;
        }
        aliveEntities.push_back(entity);
        std::cout << "[ECS] Created entity ID: " 
                  << entity
                  << " | Total alive: " 
                  << aliveEntities.size() 
                  << std::endl;
        return entity;
    }

    void DestroyEntity(
        Entity entity)
    {
        auto it = std::find(aliveEntities.begin(), aliveEntities.end(), entity);
        if (it == aliveEntities.end())
        {
            std::cerr << "[ECS] Warning: Tried to destroy non-existent or already dead entity ID: "
                      << entity 
                      << std::endl;
            return;
        }
        *it = aliveEntities.back();
        aliveEntities.pop_back();
        freeList.push_back(entity);
        std::cout << "[ECS] Resetting components across " 
                  << allComponentStorages.size()
                  << " storages for entity ID: " 
                  << entity 
                  << std::endl;
        for (auto& [typeId, storage] : allComponentStorages)
        {
            if (storage)
            {
                storage->ResetComponent(entity);
            }
            else
            {
                std::cerr << "[ECS] Warning: Null storage pointer for type hash " 
                          << typeId 
                          << std::endl;
            }
        }
        std::cout << "[ECS] Destroyed entity ID: " 
                  << entity
                  << " | Remaining alive: " 
                  << aliveEntities.size() 
                  << std::endl;
    }

    void DestroyAllEntities()
    {
        std::cout << "[ECS] Destroying all entities (count: " 
                  << aliveEntities.size()
                  << ", storages: " 
                  << allComponentStorages.size() 
                  << ")" 
                  << std::endl;
        for (auto& [typeId, storage] : allComponentStorages)
        {
            if (storage)
            {
                storage->ClearAllComponents();
            }
            else
            {
                std::cerr << "[ECS] Warning: Null storage during ClearAllComponents for hash " 
                          << typeId 
                          << std::endl;
            }
        }
        aliveEntities.clear();
        freeList.clear();
        nextEntity = 0;
        std::cout << "[ECS] All entities cleared and nextEntity reset to 0" 
                  << std::endl;
    }

    const std::vector<Entity>& GetAllEntities() 
    const
    {
        return aliveEntities;
    }

    template <typename T>
    void AddComponentToStorage(
        Entity entity, 
        const T& component)
    {
        GetStorage<T>().AddComponent(entity, component);
    }

    template <typename T>
    void ResetStorageComponent(
        Entity entity)
    {
        GetStorage<T>().ResetComponent(entity);
    }

    template <typename T>
    bool StorageHasComponent(
        Entity entity)
    {
        return GetStorage<T>().HasComponent(entity);
    }

    template <typename T>
    T& GetStorageComponent(
        Entity entity)
    {
        return GetStorage<T>().GetComponent(entity);
    }

private:
    EntityManager()
    {
        std::cout << "[ECS] EntityManager initialized" 
                  << std::endl;
    }

    template <typename T>
    ComponentStorage<T>& GetStorage()
    {
        static ComponentStorage<T> storage;
        size_t hash = typeid(T).hash_code();
        static bool registered = false;
        if (!registered)
        {
            allComponentStorages[hash] = &storage;
            registered = true;
            std::cout << "[ECS] Registered component storage for type '" 
                      << typeid(T).name()
                      << "' (hash: " 
                      << hash 
                      << ", total storages: " 
                      << allComponentStorages.size() 
                      << ")"
                      << std::endl;
        }
        return storage;
    }
    Entity nextEntity = 0;
    std::vector<Entity> aliveEntities;
    std::vector<Entity> freeList;
    std::unordered_map<size_t, BaseComponentStorage*> allComponentStorages;
};