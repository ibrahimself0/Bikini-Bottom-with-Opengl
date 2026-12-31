#include <bb/Renderer.h>
#include <bb/Config.h>
#include <bb/Geometry.h>

#include <algorithm>
#include <cmath>

namespace bb
{
Renderer::Renderer()
    : surfaceShader_("shaders/surface.vert", "shaders/surface.frag"),
      waterShader_("shaders/water.vert", "shaders/water.frag"),
      backdropShader_("shaders/backdrop.vert", "shaders/backdrop.frag"),
      skyboxShader_("shaders/skybox.vert", "shaders/skybox.frag")
{
    geometry::MeshData cube;
    geometry::AppendBox(cube, { -1.0f, -1.0f, -1.0f }, { 1.0f, 1.0f, 1.0f }, glm::vec3(1.0f));
    skyboxMesh_ = oph::Mesh(cube.vertices, cube.indices);
}

void Renderer::BeginFrame(const glm::mat4& view, const glm::mat4& projection,
                          const glm::vec3& cameraPosition, float time,
                          const LightSystem& lights, const TextureManager& textures)
{
    view_ = view;
    projection_ = projection;
    cameraPosition_ = cameraPosition;
    time_ = time;
    lights_ = &lights;
    transparentPass_ = false;

    glClearColor(0.04f, 0.19f, 0.32f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    depthWriteEnabled_ = true;

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    cullEnabled_ = true;

    glDisable(GL_BLEND);
    blendEnabled_ = false;

    const float depth = glm::clamp((kWaterSurfaceY - cameraPosition.y) / (kWaterSurfaceY - kAbyssY), 0.0f, 1.0f);
    const glm::vec3 fogColor = glm::mix(glm::vec3(0.10f, 0.52f, 0.70f), glm::vec3(0.015f, 0.10f, 0.24f), depth);

    surfaceShader_.Activate();
    surfaceShader_.SetMat4("uView", view_);
    surfaceShader_.SetMat4("uProjection", projection_);
    surfaceShader_.SetFloat("uWaterSurfaceY", kWaterSurfaceY);
    surfaceShader_.SetFloat("uCausticsStrength", lights.CausticsEnabled() ? (1.0f - 0.55f * depth) : 0.0f);
    lights_->Upload(surfaceShader_, cameraPosition_, time_);
    textures.Get("caustics").Bind(1);
    surfaceShader_.SetInt("uCaustics", 1);

    waterShader_.Activate();
    waterShader_.SetMat4("uView", view_);
    waterShader_.SetMat4("uProjection", projection_);
    waterShader_.SetVec3("uCameraPosition", cameraPosition_);
    waterShader_.SetVec3("uFogColor", fogColor);
    waterShader_.SetFloat("uFogStart", kFogStart);
    waterShader_.SetFloat("uFogEnd", kFogEnd);
    waterShader_.SetFloat("uTime", time_);
    textures.Get("caustics").Bind(1);
    waterShader_.SetInt("uCaustics", 1);

    backdropShader_.Activate();
    backdropShader_.SetVec3("uCameraPosition", cameraPosition_);
    backdropShader_.SetVec3("uFogColor", fogColor);
    backdropShader_.SetFloat("uWaterSurfaceY", kWaterSurfaceY);
    backdropShader_.SetFloat("uTime", time_);
    backdropShader_.SetFloat("uCausticsStrength", lights.CausticsEnabled() ? (1.0f - 0.55f * depth) : 0.0f);
    textures.Get("caustics").Bind(1);
    backdropShader_.SetInt("uCaustics", 1);

    surfaceShader_.Activate(); // default program for opaque objects
}

void Renderer::EndFrame()
{
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void Renderer::DrawBackdrop(const SceneObject& backdrop, const TextureManager& /*textures*/)
{
    backdropShader_.Activate();
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    backdropShader_.SetMat4("uModel", backdrop.ModelMatrix());
    backdrop.Mesh().Draw();

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    surfaceShader_.Activate();
}

void Renderer::DrawSkybox(const Texture& skybox, const TextureManager& /*textures*/)
{
    const float depth = glm::clamp((kWaterSurfaceY - cameraPosition_.y) / (kWaterSurfaceY - kAbyssY), 0.0f, 1.0f);
    const glm::vec3 fogColor = glm::mix(glm::vec3(0.10f, 0.52f, 0.70f), glm::vec3(0.015f, 0.10f, 0.24f), depth);

    skyboxShader_.Activate();
    skyboxShader_.SetMat4("uView", view_);
    skyboxShader_.SetMat4("uProjection", projection_);
    skyboxShader_.SetVec3("uFogColor", fogColor);
    skyboxShader_.SetFloat("uDepth", depth);
    skyboxShader_.SetFloat("uTime", time_);
    skybox.BindCube(2);
    skyboxShader_.SetInt("uSkybox", 2);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    skyboxMesh_.Draw();

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    surfaceShader_.Activate();
}

void Renderer::SetupSurfaceMaterial(const Material& material, const TextureManager& textures)
{
    surfaceShader_.Activate();
    surfaceShader_.SetMat4("uView", view_);
    surfaceShader_.SetMat4("uProjection", projection_);
    surfaceShader_.SetVec3("uMaterialColor", material.color);
    surfaceShader_.SetFloat("uAlpha", material.alpha);
    surfaceShader_.SetFloat("uShininess", material.shininess);
    surfaceShader_.SetFloat("uReflectivity", material.reflectivity);
    surfaceShader_.SetVec3("uEmissive", material.emissive);
    surfaceShader_.SetFloat("uReceivesCaustics", material.receivesCaustics ? 1.0f : 0.0f);
    surfaceShader_.SetInt("uHasTexture", material.texture.empty() ? 0 : 1);
    textures.Get(material.texture).Bind(0);
    surfaceShader_.SetInt("tex0", 0);

    const bool wantCull = !material.twoSided;
    if (wantCull != cullEnabled_)
    {
        if (wantCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        cullEnabled_ = wantCull;
    }
}

void Renderer::DrawObject(const SceneObject& object, const TextureManager& textures)
{
    if (!object.visible || !object.HasMesh())
    {
        return;
    }
    SetupSurfaceMaterial(object.material, textures);
    surfaceShader_.SetMat4("uModel", object.ModelMatrix());
    object.Mesh().Draw();
}

void Renderer::DrawObjects(const std::vector<const SceneObject*>& objects, const TextureManager& textures)
{
    for (const SceneObject* object : objects)
    {
        if (object != nullptr)
        {
            DrawObject(*object, textures);
        }
    }
}

void Renderer::DrawTransparent(const std::vector<const SceneObject*>& objects,
                               const glm::vec3& cameraPosition, const TextureManager& textures)
{
    std::vector<const SceneObject*> sorted;
    sorted.reserve(objects.size());
    for (const SceneObject* object : objects)
    {
        if (object != nullptr && object->visible && object->HasMesh())
        {
            sorted.push_back(object);
        }
    }
    std::sort(sorted.begin(), sorted.end(), [&cameraPosition](const SceneObject* a, const SceneObject* b)
    {
        const float da = glm::dot(a->position - cameraPosition, a->position - cameraPosition);
        const float db = glm::dot(b->position - cameraPosition, b->position - cameraPosition);
        return da > db; // back to front
    });

    if (!blendEnabled_)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        blendEnabled_ = true;
    }
    glDepthMask(GL_FALSE);
    depthWriteEnabled_ = false;
    transparentPass_ = true;

    for (const SceneObject* object : sorted)
    {
        DrawObject(*object, textures);
    }

    transparentPass_ = false;
    glDepthMask(GL_TRUE);
    depthWriteEnabled_ = true;
    glEnable(GL_CULL_FACE);
    cullEnabled_ = true;
}

void Renderer::DrawWaterSurface(const SceneObject& surface, const TextureManager& /*textures*/)
{
    if (!surface.visible || !surface.HasMesh())
    {
        return;
    }
    waterShader_.Activate();
    waterShader_.SetMat4("uModel", surface.ModelMatrix());
    surface.Mesh().Draw();
    surfaceShader_.Activate();
}

void Renderer::DrawDebugMesh(const SceneObject& debugObject, const TextureManager& textures)
{
    if (!debugObject.HasMesh())
    {
        return;
    }
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    Material debugMaterial = materials::Glow({ 0.25f, 1.0f, 0.45f }, 0.9f);
    debugMaterial.twoSided = true;
    SetupSurfaceMaterial(debugMaterial, textures);
    surfaceShader_.SetMat4("uModel", debugObject.ModelMatrix());
    debugObject.Mesh().Draw();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}
} // namespace bb
