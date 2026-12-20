#pragma once

#include "Common.h"
#include <string>
#include <unordered_map>

class ResourceManager {
public:
    static ResourceManager& GetInstance();

    // Delete copy operations for Singleton pattern
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    // Texture management
    Texture2D& LoadTexture(const std::string& name, const std::string& filepath, bool pixelArt = false);
    Texture2D& GetTexture(const std::string& name);
    bool HasTexture(const std::string& name) const;
    void UnloadTexture(const std::string& name);
    void UnloadAll();

    // Load all runtime game textures from the assets folder
    void InitializeDefaultAssets();

private:
    ResourceManager() = default;
    ~ResourceManager();

    std::unordered_map<std::string, Texture2D> m_textures;
    Texture2D m_fallbackTexture{};
    bool m_fallbackCreated = false;

    void CreateFallbackTexture();
};
