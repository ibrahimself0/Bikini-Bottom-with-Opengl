# `oph` Cheat Sheet

One-page API reference. Full explanations live in `README.md`.

---

## Include + link

```cmake
add_subdirectory(path/to/opengl-helper-classes)
target_link_libraries(MyGame PRIVATE oph::oph)
```

```cpp
#include <glad/glad.h>      // first
#include <GLFW/glfw3.h>
#include <oph/Camera.h>
#include <oph/Controls.h>
#include <oph/Mesh.h>
#include <oph/Shader.h>
#include <oph/SmoothValue.h>
#include <oph/Vertex.h>
```

---

## Object model

```
VAO  ── remembers ──►  4 attribute formats + the bound EBO
VBO  ── raw vertex bytes
EBO  ── raw uint32 indices
Shader ── GPU program that consumes attributes/uniforms
```

---

## Golden order

```cpp
// setup
vao.Bind();
vbo.SetData(vertices, bytes, GL_STATIC_DRAW);
ebo.SetData(indices, bytes);              // VAO must be bound
vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, position));
vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, normal));
vao.LinkAttrib(vbo, 2, 2, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, texCoord));
vao.LinkAttrib(vbo, 3, 3, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, color));
vao.Unbind();

// draw
shader.Activate();
shader.SetMat4("uModel", model);
shader.SetMat4("uView", camera.View());
shader.SetMat4("uProjection", camera.Projection(aspect));
mesh.Draw();                              // binds its own VAO + glDrawElements
```

`Mesh` does all of the setup above for you.

---

## `Vertex`

| Field | GLSL | Location | Components |
| --- | --- | --- | --- |
| `position` | `aPos` | 0 | 3 |
| `normal` | `aNormal` | 1 | 3 |
| `texCoord` | `aTexCoord` | 2 | 2 |
| `color` | `aColor` | 3 | 3 |

`sizeof(Vertex) == 44`, stride = `sizeof(Vertex)`, offset = `offsetof(Vertex, field)`.

---

## `VBO`

```cpp
oph::VBO vbo;                                    // empty
oph::VBO vbo(data, bytes);                       // upload once
oph::VBO vbo(data, bytes, GL_DYNAMIC_DRAW);      // animated

vbo.SetData(data, bytes, usage);                 // glBufferData (realloc)
vbo.Update(data, bytes);                         // glBufferSubData @ 0
vbo.Update(data, bytes, byteOffset);             // partial overwrite
vbo.Bind(); oph::VBO::Unbind();                  // GL_ARRAY_BUFFER
vbo.Delete();                                    // optional, dtor does it
```

Usage: `GL_STATIC_DRAW` / `GL_DYNAMIC_DRAW` / `GL_STREAM_DRAW`.
`Update` throws `std::out_of_range` past the allocation.

---

## `EBO`

```cpp
oph::EBO ebo(indices, indexCount * sizeof(GLuint));
ebo.SetData(indices, bytes, GL_STATIC_DRAW);
ebo.Bind(); oph::EBO::Unbind();                  // GL_ELEMENT_ARRAY_BUFFER
```

Bind it **while the VAO is bound** to make the VAO remember it.

---

## `VAO`

```cpp
oph::VAO vao;
vao.Bind();
vao.LinkAttrib(vbo, layout, componentCount, GL_FLOAT,
               strideBytes, reinterpret_cast<const void*>(byteOffset));
vao.Unbind();
```

| Param | Example |
| --- | --- |
| `layout` | shader `location = 0` |
| `componentCount` | `vec3` → 3, `vec2` → 2 |
| `strideBytes` | `sizeof(oph::Vertex)` |
| `byteOffset` | `offsetof(oph::Vertex, normal)` cast to `const void*` |

---

## `Mesh`

```cpp
oph::Mesh mesh(vertices, indices);
oph::Mesh dynamic(vertices, indices, GL_DYNAMIC_DRAW);

dynamic.UpdateVertices(vertices);   // same vertex count as SetData
mesh.Draw();                        // indexed GL_TRIANGLES
mesh.IsValid();
mesh.GetIndexCount();
mesh.Delete();                      // optional
```

Move-only. A moved-from mesh is safe to destroy. `UpdateVertices` throws if the
vertex count changed.

---

## `Shader`

```cpp
oph::Shader shader("shaders/basic.vert", "shaders/basic.frag");
shader.Activate();                  // required before setting uniforms
shader.SetInt / SetBool / SetFloat
shader.SetVec2 / SetVec3 / SetVec4
shader.SetMat3 / SetMat4
shader.GetUniformLocation("name");  // cached, -1 if absent
shader.GetID();
shader.Delete();                    // optional
```

Throws `std::runtime_error` with the compile/link log or file path on failure.
Uniforms are per active program, so call `Activate()` first.

---

## `Camera`

```cpp
oph::Camera camera;

camera.Orbit(dx, dy);      // yaw/pitch deltas (radians)
camera.Pan(dx, dy);        // slide target in camera-right/up
camera.Zoom(amount);       // add to distance
camera.Reset();

glm::mat4 view = camera.View();
glm::mat4 proj = camera.Projection(aspect);
glm::vec3 pos  = camera.Position();

camera.SetTarget({0, 1, 0});
camera.SetDistance(6.0f);
camera.SetYawPitch(yaw, pitch);
camera.SetFov(60.0f);
camera.SetClipPlanes(0.05f, 250.0f);
camera.SetDistanceLimits(1.0f, 40.0f);
camera.SetPitchLimits(-1.2f, 1.2f);
```

Defaults: pitch `0.12`, distance `7.2`, target `(0, 0.62, 0)`, FOV `45`,
near `0.1`, far `100`, distance `3.5…14`, pitch `±1.35`.

---

## `SmoothValue` (generalized `FanController`)

```cpp
oph::SmoothValue value(110.0f, 6.0f);   // start value, rate
value.SetRange(6.0f, 150.0f);
value.SetTarget(150.0f);
value.SnapTo(90.0f);
value.SetRate(8.0f);

float v = value.Update(dt);             // once per frame
value.Value();
value.Target();
value.IsSettled();
```

`current += (target - current) * (1 - exp(-rate * dt))`.
Snaps when the gap is < `0.01`. `rate <= 0` snaps immediately.

---

## `Controls`

```cpp
oph::Controls controls(window, camera);

controls.SetKeyHandler([](int key, int action, int mods) {
    if (action == GLFW_PRESS && key == GLFW_KEY_L) { /* ... */ }
});

controls.Update(dt);                    // arrow-key pan, once per frame

controls.SetOrbitSensitivity(0.007f);
controls.SetPanSensitivity(0.006f);
controls.SetZoomSensitivity(0.35f);
controls.SetPanSpeed(2.2f);
controls.SetCloseOnEscape(false);
controls.SetEnabled(false);
```

Built in: left-drag orbit, right-drag pan, scroll zoom, arrow-key pan, Esc close.
Does not use `glfwSetWindowUserPointer`.

---

## Loop skeleton

```cpp
double previous = glfwGetTime();
while (!glfwWindowShouldClose(window))
{
    double now = glfwGetTime();
    float dt = static_cast<float>(now - previous);
    previous = now;

    controls.Update(dt);
    float animated = value.Update(dt);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader.Activate();
    shader.SetMat4("uModel", model);
    shader.SetMat4("uView", camera.View());
    shader.SetMat4("uProjection", camera.Projection(aspect));
    shader.SetFloat("uTime", static_cast<float>(now));

    mesh.Draw();

    glfwSwapBuffers(window);
    glfwPollEvents();
}
```

---

## Rules that prevent 90% of bugs

1. Destroy GL objects **before** `glfwDestroyWindow` / `glfwTerminate`.
2. Bind the EBO while the VAO is bound.
3. Call `Activate()` before setting uniforms.
4. Upload indices as `GLuint` and draw with `GL_UNSIGNED_INT`.
5. Keep the EBO/VAO alive as long as the mesh is drawn.
6. Do not copy `Mesh`/`VBO`/`EBO`/`VAO`/`Shader` — move them instead.
7. `UpdateVertices` needs the same vertex count as `SetData`.
8. Compile GLAD exactly once (bundled in `oph` by default).
9. Include `<glad/glad.h>` before `<GLFW/glfw3.h>` (or define `GLFW_INCLUDE_NONE`).
10. Shader/texture paths are relative to the process working directory.
