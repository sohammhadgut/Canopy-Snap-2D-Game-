#include "ResourceManager.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace {
std::string ResolveAssetPath(const std::string& filepath) {
    if (fs::path(filepath).is_absolute()) return filepath;
    if (FileExists(filepath.c_str())) return filepath;

    const std::string parentRelative = "../" + filepath;
    if (FileExists(parentRelative.c_str())) return parentRelative;

#ifdef CANOPY_ASSET_DIR
    std::string assetRelative = filepath;
    constexpr const char* assetPrefix = "assets/";
    if (assetRelative.rfind(assetPrefix, 0) == 0) {
        assetRelative.erase(0, std::char_traits<char>::length(assetPrefix));
    }
    const fs::path projectAsset = fs::path(CANOPY_ASSET_DIR) / assetRelative;
    if (fs::exists(projectAsset)) return projectAsset.string();
#endif
    return filepath;
}
} // namespace

ResourceManager& ResourceManager::GetInstance() {
    static ResourceManager instance;
    return instance;
}

ResourceManager::~ResourceManager() {
    UnloadAll();
}

void ResourceManager::CreateFallbackTexture() {
    if (!m_fallbackCreated) {
        Image img = GenImageChecked(32, 32, 16, 16, MAGENTA, BLACK);
        m_fallbackTexture = LoadTextureFromImage(img);
        UnloadImage(img);
        m_fallbackCreated = true;
    }
}

Texture2D& ResourceManager::LoadTexture(const std::string& name, const std::string& filepath, bool pixelArt) {
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        return it->second;
    }

    const std::string resolvedPath = ResolveAssetPath(filepath);

    if (FileExists(resolvedPath.c_str())) {
        Texture2D tex = ::LoadTexture(resolvedPath.c_str());
        SetTextureFilter(tex, pixelArt ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
        m_textures[name] = tex;
        std::cout << "[ResourceManager] Loaded texture: " << name << " from " << resolvedPath << std::endl;
        return m_textures[name];
    }

    std::cerr << "[ResourceManager] Warning: Texture file not found: " << filepath
              << ". Using in-memory fallback." << std::endl;
    CreateFallbackTexture();
    return m_fallbackTexture;
}

Texture2D& ResourceManager::GetTexture(const std::string& name) {
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        return it->second;
    }
    CreateFallbackTexture();
    return m_fallbackTexture;
}

bool ResourceManager::HasTexture(const std::string& name) const {
    return m_textures.find(name) != m_textures.end();
}

void ResourceManager::UnloadTexture(const std::string& name) {
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        ::UnloadTexture(it->second);
        m_textures.erase(it);
    }
}

void ResourceManager::UnloadAll() {
    for (auto& pair : m_textures) {
        ::UnloadTexture(pair.second);
    }
    m_textures.clear();

    if (m_fallbackCreated) {
        ::UnloadTexture(m_fallbackTexture);
        m_fallbackCreated = false;
    }
}

void ResourceManager::InitializeDefaultAssets() {
    // Smooth bilinear filtering for high-resolution character, prop, and foliage textures
    LoadTexture("player", "assets/textures/player.png", false);
    LoadTexture("collectable_gem", "assets/textures/collectable_gem.png", false);
    LoadTexture("snap_anchor", "assets/textures/snap_anchor.png", false);
    LoadTexture("thorn_cluster", "assets/textures/thorn_cluster.png", false);
    LoadTexture("moss_platform", "assets/textures/moss_platform.png", false);
    LoadTexture("jungle_hanging_vines", "assets/textures/jungle_hanging_vines.png", false);

    for (int i = 0; i < 8; ++i) {
        const std::string key = "jungle_tree_" + std::to_string(i);
        LoadTexture(key, "assets/textures/" + key + ".png", false);
    }

    // Crisp point filtering for pixel-art parallax backdrop layers
    LoadTexture("bg_layer_0", "assets/stringstar fields/background_0.png", true);
    LoadTexture("bg_layer_1", "assets/stringstar fields/background_1.png", true);
    LoadTexture("bg_layer_2", "assets/stringstar fields/background_2.png", true);
}
