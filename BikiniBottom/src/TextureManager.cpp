#include <bb/TextureManager.h>

#include <stdexcept>

namespace bb
{
TextureManager::TextureManager()
    : white_(std::make_unique<Texture>(Texture::SolidWhite()))
{
}

void TextureManager::LoadAll(const std::string& directory)
{
    static const char* kNames[] = {
        "sand", "rock", "trench", "pineapple", "wood", "metal",
        "tile", "road", "coral", "glass", "caustics", "bubble", "seaweed"
    };
    for (const char* name : kNames)
    {
        const std::string key = name;
        const std::string path = directory + "/" + key + ".png";
        textures_[key] = std::make_unique<Texture>(path, true, true);
    }
    // Bubble sprites and restaurant nameplates clamp to the edge so they do not tile.
    textures_["bubble"] = std::make_unique<Texture>(directory + "/bubble.png", false, true);
    textures_["spongbob"] = std::make_unique<Texture>(directory + "/spongbob.png", false, true);
    static const char* kNameplates[] = {
        "name_krusty_krab", "name_chum_bucket"
    };
    for (const char* name : kNameplates)
    {
        const std::string key = name;
        textures_[key] = std::make_unique<Texture>(directory + "/" + key + ".png", false, true);
    }
    skybox_ = std::make_unique<Texture>(Texture::CubeMap(directory + "/skybox"));
}

const Texture& TextureManager::Get(const std::string& name) const
{
    if (name.empty())
    {
        return *white_;
    }
    const auto it = textures_.find(name);
    if (it == textures_.end())
    {
        throw std::runtime_error("TextureManager: unknown texture '" + name + "'");
    }
    return *it->second;
}

bool TextureManager::Has(const std::string& name) const
{
    return textures_.find(name) != textures_.end();
}
} // namespace bb
