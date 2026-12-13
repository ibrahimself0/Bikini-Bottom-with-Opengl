# Vendored third-party dependencies

These files are vendored so the repository builds offline on Windows x64 with
MSVC. They are not part of the `oph` library and keep their original licenses.

| Component | Version / source | License |
| --- | --- | --- |
| GLFW (`include/GLFW`, `lib/glfw3.lib`) | GLFW 3.5.x, Windows x64 static lib | zlib/libpng — https://www.glfw.org/license.html |
| GLAD (`include/glad`, `include/KHR`, `glad.c`) | GLAD-generated OpenGL 3.3 core loader | MIT — https://github.com/Dav1dde/glad |
| GLM (`include/glm`) | GLM (header-only math) | MIT — https://github.com/g-truc/glm |

Before publishing this repository publicly, consider adding the full license
texts from the upstream projects. They are intentionally kept in their original
form and are not covered by this repository's `LICENSE`.

## Replacing the dependencies

* **GLFW**: replace `include/GLFW` and `lib/glfw3.lib` with a build for your
  target architecture/toolset, or use `find_package(glfw3)` on non-Windows.
* **GLAD**: regenerate for your desired GL version/profile, replacing
  `include/glad`, `include/KHR` and `glad.c`. If you already provide GLAD in your
  application, configure with `-DOPH_BUNDLE_GLAD=OFF`.
* **GLM**: replace `include/glm` with any recent GLM release.
