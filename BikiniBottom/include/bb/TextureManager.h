#pragma once

#include <bb/Texture.h>

#include <memory>
#include <string>
#include <unordered_map>

namespace bb
{
// Central cache of named textures loaded from assets/textures/<name>.png.
class TextureManager
{
public:
    TextureManager();

    void LoadAll(const std::string& directory = "assets/textures");
    const Texture& Get(const std::string& name) const;
    bool Has(const std::string& name) const;
    const Texture& White() const { return *white_; }
    const Texture& Skybox() const { return *skybox_; }

private:
    std::unordered_map<std::string, std::unique_ptr<Texture>> textures_;
    std::unique_ptr<Texture> white_;
    std::unique_ptr<Texture> skybox_;
};
} // namespace bb
