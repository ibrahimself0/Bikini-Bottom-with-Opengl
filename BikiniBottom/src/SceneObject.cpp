#include <bb/SceneObject.h>

namespace bb
{
SceneObject::SceneObject(geometry::MeshData data, Material material,
                         glm::vec3 position, std::string name)
    : material(std::move(material)), position(position), name(std::move(name))
{
    SetMesh(std::move(data));
}

void SceneObject::SetMesh(geometry::MeshData data)
{
    if (data.Empty())
    {
        mesh_.reset();
        return;
    }
    if (!mesh_)
    {
        mesh_ = std::make_unique<oph::Mesh>(data.vertices, data.indices);
    }
    else
    {
        mesh_->SetData(data.vertices, data.indices);
    }
}

glm::mat4 SceneObject::ModelMatrix() const
{
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    return glm::scale(model, scale);
}
} // namespace bb
