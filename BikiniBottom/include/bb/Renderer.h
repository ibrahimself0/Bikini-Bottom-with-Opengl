#pragma once

#include <bb/LightSystem.h>
#include <bb/Material.h>
#include <bb/SceneObject.h>
#include <bb/TextureManager.h>

#include <glm/glm.hpp>
#include <oph/Shader.h>

#include <vector>

namespace bb
{
// Owns the three GLSL programs and drives the opaque -> transparent render order.
class Renderer
{
public:
    Renderer();

    void BeginFrame(const glm::mat4& view, const glm::mat4& projection,
                    const glm::vec3& cameraPosition, float time,
                    const LightSystem& lights, const TextureManager& textures);
    void EndFrame();

    void DrawBackdrop(const SceneObject& backdrop, const TextureManager& textures);
    void DrawSkybox(const Texture& skybox, const TextureManager& textures);
    void DrawObject(const SceneObject& object, const TextureManager& textures);
    void DrawObjects(const std::vector<const SceneObject*>& objects, const TextureManager& textures);
    void DrawTransparent(const std::vector<const SceneObject*>& objects,
                         const glm::vec3& cameraPosition, const TextureManager& textures);
    void DrawWaterSurface(const SceneObject& surface, const TextureManager& textures);
    void DrawDebugMesh(const SceneObject& debugObject, const TextureManager& textures);

private:
    void SetupSurfaceMaterial(const Material& material, const TextureManager& textures);

    oph::Shader surfaceShader_;
    oph::Shader waterShader_;
    oph::Shader backdropShader_;
    oph::Shader skyboxShader_;
    oph::Mesh skyboxMesh_;

    glm::mat4 view_{ 1.0f };
    glm::mat4 projection_{ 1.0f };
    glm::vec3 cameraPosition_{ 0.0f };
    float time_ = 0.0f;
    const LightSystem* lights_ = nullptr;
    bool transparentPass_ = false;
    bool blendEnabled_ = false;
    bool cullEnabled_ = true;
    bool depthWriteEnabled_ = true;
};
} // namespace bb
