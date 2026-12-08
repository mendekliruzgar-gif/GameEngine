#pragma once

#include <glad/glad.h>
#include <string>
#include <unordered_map>
#include <iostream>
#include "../../Assets/Textures/stb_image.h"

class TextureManager
{
public:
    static std::unordered_map<std::string, GLuint>& GetCache()
    {
        static std::unordered_map<std::string, GLuint> textureCache;
        return textureCache;
    }

    static std::string ResolvePath(
        const std::string& rawPath)
    {
        const std::string expectedFolder = "Assets/Textures/";
        if (rawPath.empty())
        {
            std::cerr << "[TextureManager] Warning: ResolvePath received empty texture path"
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
        std::cout << "[TextureManager] Resolved texture path: '" 
                  << rawPath
                  << "': '" 
                  << resolved 
                  << "'" 
                  << std::endl;
        return resolved;
    }

    static GLuint LoadTexture(
        const std::string& rawPath)
    {
        std::string resolvedPath = ResolvePath(rawPath);
        if (resolvedPath.empty())
        {
            std::cerr << "[TextureManager] ERROR: Cannot load texture from empty path"
                      << std::endl;
            return 0;
        }
        auto& cache = GetCache();
        auto cachedIt = cache.find(resolvedPath);
        if (cachedIt != cache.end())
        {
            std::cout << "[TextureManager] Cache HIT for texture: '" 
                      << resolvedPath
                      << "' (ID: " 
                      << cachedIt->second 
                      << ")" 
                      << std::endl;
            return cachedIt->second;
        }
        std::cout << "[TextureManager] Cache MISS. Loading texture from disk: '"
                  << resolvedPath 
                  << "'" 
                  << std::endl;
        GLuint textureID = 0;
        glGenTextures(1, &textureID);
        std::cout << "[TextureManager] Generated texture ID: " 
                  << textureID
                  << " for '" 
                  << resolvedPath 
                  << "'" 
                  << std::endl;
        int width = 0;
        int height = 0;
        int nrChannels = 0;
        stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(resolvedPath.c_str(), &width, &height, &nrChannels, 0);
        if (!data)
        {
            std::cerr << "[TextureManager] ERROR: stbi_load failed for '" 
                      << resolvedPath
                      << "' | reason: "
                      << (stbi_failure_reason() 
                            ? stbi_failure_reason() 
                            : "unknown")
                      << std::endl;
            if (textureID != 0)
            {
                glDeleteTextures(1, &textureID);
                std::cerr << "[TextureManager] Deleted failed texture ID: " 
                          << textureID
                          << std::endl;
            }
            return 0;
        }
        GLenum format = GL_RGB;
        if (nrChannels == 1)
        {
            format = GL_RED;
        }
        else if (nrChannels == 3)
        {
            format = GL_RGB;
        }
        else if (nrChannels == 4)
        {
            format = GL_RGBA;
        }
        else
        {
            std::cerr << "[TextureManager] Warning: Unexpected channel count (" 
                      << nrChannels
                      << ") for '" 
                      << resolvedPath 
                      << "', defaulting to GL_RGB" 
                      << std::endl;
        }
        std::cout << "[TextureManager] Uploading texture '" 
                  << resolvedPath
                  << "' (" 
                  << width 
                  << "x" 
                  << height
                  << ", channels: " 
                  << nrChannels 
                  << ", ID: " 
                  << textureID 
                  << ")"
                  << std::endl;
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        stbi_image_free(data);
        cache[resolvedPath] = textureID;
        std::cout << "[TextureManager] Cached texture '" 
                  << resolvedPath
                  << "' with ID: " 
                  << textureID
                  << " (total cached: " 
                  << cache.size() 
                  << ")" 
                  << std::endl;
        return textureID;
    }

    static GLuint GetOrLoadTexture(
        const std::string& rawPath, 
        GLuint fallbackTextureID)
    {
        if (rawPath.empty())
        {
            std::cout << "[TextureManager] Empty texture path; using fallback texture ID: "
                      << fallbackTextureID 
                      << std::endl;
            return fallbackTextureID;
        }
        GLuint loadedID = LoadTexture(rawPath);
        if (loadedID == 0)
        {
            std::cerr << "[TextureManager] Warning: Failed to load '" 
                      << rawPath
                      << "', falling back to texture ID: " 
                      << fallbackTextureID 
                      << std::endl;
            return fallbackTextureID;
        }
        return loadedID;
    }

    static void ClearCache()
    {
        auto& cache = GetCache();
        std::cout << "[TextureManager] Clearing texture cache (entries: "
                  << cache.size() 
                  << ")" 
                  << std::endl;
        for (auto& [path, texID] : cache)
        {
            if (texID != 0)
            {
                std::cout << "[TextureManager] Deleting cached texture ID: " 
                          << texID
                          << " ('" 
                          << path 
                          << "')" 
                          << std::endl;
                glDeleteTextures(1, &texID);
            }
            else
            {
                std::cerr << "[TextureManager] Warning: Zero texture ID in cache for '"
                          << path 
                          << "'" 
                          << std::endl;
            }
        }
        cache.clear();
        std::cout << "[TextureManager] Texture cache cleared" 
                  << std::endl;
    }
};