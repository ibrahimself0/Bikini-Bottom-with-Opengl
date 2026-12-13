#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <oph/Camera.h>
#include <oph/Controls.h>
#include <oph/Mesh.h>
#include <oph/Shader.h>
#include <oph/SmoothValue.h>
#include <oph/Vertex.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
void FramebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
}

void AddFace(std::vector<oph::Vertex>& vertices, std::vector<GLuint>& indices,
             const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d,
             const glm::vec3& normal, const glm::vec3& color)
{
    const GLuint base = static_cast<GLuint>(vertices.size());
    const glm::vec3 corners[4] = { a, b, c, d };
    const glm::vec2 uvs[4] = {
        { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f }
    };

    for (int i = 0; i < 4; i++)
    {
        vertices.push_back(oph::Vertex{ corners[i], normal, uvs[i], color });
    }

    indices.insert(indices.end(),
                   { base, base + 1, base + 2, base, base + 2, base + 3 });
}

void BuildCube(std::vector<oph::Vertex>& vertices, std::vector<GLuint>& indices)
{
    const float s = 0.8f;

    // Corners are ordered counter-clockwise when viewed from outside the face.
    AddFace(vertices, indices,
            { -s, -s, s }, { s, -s, s }, { s, s, s }, { -s, s, s },
            { 0.0f, 0.0f, 1.0f }, { 0.90f, 0.36f, 0.30f }); // front
    AddFace(vertices, indices,
            { s, -s, -s }, { -s, -s, -s }, { -s, s, -s }, { s, s, -s },
            { 0.0f, 0.0f, -1.0f }, { 0.30f, 0.52f, 0.90f }); // back
    AddFace(vertices, indices,
            { s, -s, s }, { s, -s, -s }, { s, s, -s }, { s, s, s },
            { 1.0f, 0.0f, 0.0f }, { 0.95f, 0.80f, 0.32f }); // right
    AddFace(vertices, indices,
            { -s, -s, -s }, { -s, -s, s }, { -s, s, s }, { -s, s, -s },
            { -1.0f, 0.0f, 0.0f }, { 0.42f, 0.85f, 0.52f }); // left
    AddFace(vertices, indices,
            { -s, s, s }, { s, s, s }, { s, s, -s }, { -s, s, -s },
            { 0.0f, 1.0f, 0.0f }, { 0.88f, 0.88f, 0.94f }); // top
    AddFace(vertices, indices,
            { -s, -s, -s }, { s, -s, -s }, { s, -s, s }, { -s, -s, s },
            { 0.0f, -1.0f, 0.0f }, { 0.55f, 0.46f, 0.76f }); // bottom
}

void PrintControls()
{
    std::cout << "OpenGL Helper Classes - Example\n"
              << "  Left drag    orbit\n"
              << "  Right drag   pan\n"
              << "  Arrow keys   pan\n"
              << "  Scroll       zoom\n"
              << "  Space        toggle tilt animation\n"
              << "  L            toggle lighting\n"
              << "  R            reset camera\n"
              << "  Esc          exit\n";
}
} // namespace

int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1100, 800, "OpenGL Helper Classes", nullptr, nullptr);
    if (window == nullptr)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGL())
    {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    try
    {
        PrintControls();

        // All GL objects live in this scope so they are destroyed while the
        // context still exists (before glfwDestroyWindow/glfwTerminate).
        oph::Shader shader("shaders/basic.vert", "shaders/basic.frag");

        std::vector<oph::Vertex> vertices;
        std::vector<GLuint> indices;
        BuildCube(vertices, indices);
        oph::Mesh cube(vertices, indices);

        oph::Camera camera;
        oph::SmoothValue tiltDegrees(0.0f, 6.0f);
        tiltDegrees.SetRange(0.0f, 45.0f);

        bool lighting = true;
        oph::Controls controls(window, camera);
        controls.SetKeyHandler(
            [&](int key, int action, int /*mods*/)
            {
                if (action != GLFW_PRESS)
                {
                    return;
                }
                if (key == GLFW_KEY_SPACE)
                {
                    tiltDegrees.SetTarget(tiltDegrees.Target() > 0.0f ? 0.0f : 45.0f);
                }
                else if (key == GLFW_KEY_L)
                {
                    lighting = !lighting;
                }
                else if (key == GLFW_KEY_R)
                {
                    camera.Reset();
                }
            });

        double previousTime = glfwGetTime();
        while (!glfwWindowShouldClose(window))
        {
            const double currentTime = glfwGetTime();
            const float deltaTime = static_cast<float>(currentTime - previousTime);
            previousTime = currentTime;

            controls.Update(deltaTime);
            const float tilt = tiltDegrees.Update(deltaTime);

            int width = 0;
            int height = 0;
            glfwGetFramebufferSize(window, &width, &height);
            const float aspect = height > 0 ? static_cast<float>(width) / height : 1.0f;

            glClearColor(0.06f, 0.09f, 0.13f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            const float spin = static_cast<float>(currentTime) * 0.6f;
            glm::mat4 model = glm::rotate(glm::mat4(1.0f), spin, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::rotate(model, glm::radians(tilt), glm::vec3(1.0f, 0.0f, 0.0f));

            shader.Activate();
            shader.SetMat4("uModel", model);
            shader.SetMat4("uView", camera.View());
            shader.SetMat4("uProjection", camera.Projection(aspect));
            shader.SetVec3("uCameraPosition", camera.Position());
            shader.SetVec3("uLightPosition", glm::vec3(3.0f, 4.5f, 5.0f));
            shader.SetVec3("uLightColor", glm::vec3(1.0f, 0.95f, 0.85f));
            shader.SetBool("uLighting", lighting);

            cube.Draw();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
