# OpenGL Helper Classes (`oph`) + Bikini Bottom

This repository contains the reusable `oph` OpenGL 3.3 helper library and the
**Interactive Underwater City (Bikini Bottom)** project under `BikiniBottom/`.

## Build & run Bikini Bottom (MSYS2 UCRT64 + Ninja)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S BikiniBottom -B BikiniBottom/build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON `
    -DCMAKE_C_COMPILER="C:/msys64/ucrt64/bin/gcc.exe" `
    -DCMAKE_CXX_COMPILER="C:/msys64/ucrt64/bin/g++.exe"
cmake --build BikiniBottom/build-mingw
cd BikiniBottom\build-mingw
.\BikiniBottom.exe
```

After any source change, just rebuild and run (run from the build folder so
`shaders/` and `assets/` are found):

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake --build BikiniBottom/build-mingw
cd BikiniBottom\build-mingw
.\BikiniBottom.exe
```

Zed: `.clangd` uses `BikiniBottom/build-mingw/compile_commands.json` when present
and forces the MinGW `g++` driver so includes work even before the first configure.
`.zed/settings.json` supplies `--query-driver=**/*g++*,**/*gcc*` and puts
`C:\msys64\ucrt64\bin` on clangd's `PATH` (without it, `g++.exe` cannot load its
DLLs and system includes break). Run **zed: restart language server** after
changing these files. `.zed/tasks.json` provides **Build BikiniBottom** /
**Run BikiniBottom** tasks.

Controls: `1/2/3` camera modes, `WASD` + `Space`/`Q` move, `F` pointer lock,
`F1`–`F5` sector fast travel, `B` cubemap skybox, `L` lighting,
`C` caustics, `P` collider wireframe, `R` reset, `H` help, `Esc` exit.

Roads dividing the five sectors are generated in `BikiniBottom/src/Roads.cpp`.
Zone 2 (Krusty Krab, Chum Bucket and vendor stalls) is built in
`BikiniBottom/src/Zone2KrustyKrab.cpp`; `Zone1Residential`, `Zone3ReefPark`,
`Zone4Harbor` and `LaunchPad` are comment-only placeholder header/source pairs
listing what each remaining zone must contain.
Procedural textures come from `BikiniBottom/tools/generate_textures.py` and the
restaurant nameplates from `BikiniBottom/tools/generate_nameplates.py`; the six
cubemap
skybox faces are converted from `skyboxpics/` by
`BikiniBottom/tools/convert_skybox.ps1`.

## Implementing the remaining zones

Everything shared by the map is already built: flat seabed (`Terrain.cpp`), the
connected road network (`Roads.cpp`), six base point lights plus water/fog
(`LightSystem.cpp`, `WaterAtmosphere.cpp`, `Config.h`), collision resolution
(`CollisionWorld.cpp`, `Physics.cpp`), and the renderer (`Renderer.cpp`).
**Zone 2 (`Zone2KrustyKrab.h/.cpp`) is the complete reference implementation.**
Zones 1, 3, 4 and the Launch Pad are comment-only placeholder `.h`/`.cpp` pairs
listing their requirements; fill them in one at a time and register each in
`World`.

### 1. World coordinates, scale and hard constraints

* `+X` = east, `-X` = west, `+Z` = south, `-Z` = north, `+Y` = up. The world
  spans `[-160, 160]` on X and Z (`kWorldHalfSize = 160`), with the central
  plaza at `(0, 0)`.
* **The seabed is completely flat: `y = 0` everywhere** (`Terrain::HeightAt`
  returns `0.0f`). Every structure, prop, piling, leg and support must be
  **grounded at `y = 0`** — no floating or hanging pieces (no overhead light
  shafts/cones).
* Water surface underside is at `y = 56` (`kWaterSurfaceY`); fog runs
  `120 → 520` (`kFogStart`/`kFogEnd`) and camera far clip is `1200`.
* Fixed road layer heights (do not put flat geometry in this band to avoid
  z-fighting): pavement `y = 0.050`, borders/curbs `y = 0.065`, dashes &
  crosswalks `y = 0.085`, sand edge drifts `y = 0.110`. Ground UVs tile every
  `8.0` world units (`kUvTile`), matching the seabed.
* Keep structures clear of the asphalt, borders and sand drifts. Effective
  keep-out around a corridor of width `W` is `W/2 + 4.0` (border outer
  `W/2 + 0.78`, sand drifts extend up to `3.2` beyond that); around an apron
  of radius `R`, `R + 4.0`. Zone 2's finished buildings clear pavement + border
  + sand by `1.7–5.7` units. Verify with the `P` collision wireframe and by
  orbiting overhead (`2` then left-drag/scroll).
* Zone anchors from `Config.h` (also used by `F1`–`F5` fast travel and
  `ZoneAt()`/`ZoneName()`):

| Key | Zone | Center `(x, z)` | Radius | Accent |
| --- | --- | --- | --- | --- |
| `F1` | Residential Neighborhood | `(-45, 0)` | 74 | `{1.00, 0.78, 0.25}` |
| `F2` | Krusty Krab & Plaza (built) | `(-82, 96)` | 62 | `{0.95, 0.30, 0.24}` |
| `F3` | Amusement Park & Reefs | `(85, -62)` | 62 | `{1.00, 0.42, 0.62}` |
| `F4` | Marine Harbor & Port | `(80, 95)` | 62 | `{0.30, 0.72, 0.95}` |
| `F5` | Rocket Launch Pad | `(0, -136)` | 28 | `{0.90, 0.88, 0.40}` |

### 2. Road corridors to build around

From `BikiniBottom/src/Roads.cpp`. `Main Road` direction is
`kMainDir = normalize(125, -97.2) ≈ (0.7894, -0.6138)` (SW → NE), and its
"north side" normal is `(-0.6139, -0.7894)`. `PointOnMain(s) = kMainDir * s`;
crosswalks are at `PointOnMain(s)` for each `s` in the turnoff list, plus
`(-94.73, 98)`, `(88, 122)`, `(62, 62)` and `(91.5, 100)`.

| Corridor / apron | Path or center | Width / radius |
| --- | --- | --- |
| Main Road | `PointOnMain(-120) ≈ (-94.73, 73.66)` → `PointOnMain(72) ≈ (56.84, -44.20)` | 12 |
| Northern spur + pad apron | `(0, 0)` → `(0, -136)`; apron `(0, -136)` | 9; r=16 |
| Southern branch + plaza apron | `(0, 0)` → `(78, 78)`; apron `(78, 78)` | 10; r=13 |
| Zone 1 five turnoffs + aprons | `s = -85, -60, -35, -10, +15`; `mouth = PointOnMain(s)`, `end = mouth + north * 26` | 5; r=2.5 |
| Zone 2 side street | `(-94.73, 73.66)` → `(-94.73, 122)` | 7 |
| Krusty Krab approach + apron | `PointOnMain(-48) ≈ (-37.89, 29.46)` → `(-52, 68)`; apron `(-52, 68)` | 7; r=12 |
| Southern boardwalk road | `(-94.73, 122)` → `(105, 122)` | 7 |
| Harbor connector + apron | `(78, 78)` → `(105, 122)`; apron `(105, 122)` | 8; r=9 |
| Pier deck + end cap | `(105, 122)` → `(140, 152)`; apron `(140, 152)` (no sand) | 6.5; r=3.25 |
| Lighthouse spur + apron | `(105, 122)` → `(140, 108)`; apron `(140, 108)` | 4.5; r=5.5 |
| Zone 3 park path + apron | `PointOnMain(72) ≈ (56.84, -44.20)` → `(72, -52)` → `(90, -58)` → `(110, -54)` → `(130, -62)`; apron `(130, -62)` | 5.5; r=8 |

Zone 1 turnoff endpoints (`mouth + north * 26`), west → east, for house
placement: `(-83.06, 31.65)`, `(-63.33, 16.31)`, `(-43.59, 0.96)`,
`(-23.85, -14.39)`, `(-4.12, -29.73)`.

### 3. What each remaining zone must contain

The original zone requirement text is preserved as comments in the placeholder
headers/sources; there are no wooden requirement boards in the world.

* **Zone 1 — Residential Neighborhood** (`Zone1Residential.h/.cpp`, NW):
  five themed houses on the north side of Main Road, at the ends of the five
  turnoffs ordered west → east: **ROCK, PINEAPPLE, TIKI, CONCH SHELL, TEAPOT**.
  Doors face the turnoff; houses grounded at `y = 0` and clear of the 5-unit
  turnoffs, r=2.5 aprons, curbs and sand drifts.
* **Zone 2 — Krusty Krab & Plaza** (built, `Zone2KrustyKrab.h/.cpp`, SW):
  the Krusty Krab (lobster-trap barrel roof, ribs, windows, porch, crab emblem,
  `name_krusty_krab` nameplate) west of the side street, the Chum Bucket
  (tapered steel bucket, handle arch, glowing portholes, chum vat,
  `name_chum_bucket` nameplate) across it at `(-62, 96)`, and five striped-awning
  vendor stalls south of the boardwalk at `z ∈ [133, 143]`, `x = -80, -64, -48,
  -32, -16`. Copy this file's structure for the other zones.
* **Zone 3 — Reef Park** (`Zone3ReefPark.h/.cpp`, NE): a themed park entrance
  sign near the path mouth `(72, -52)` (a diegetic park sign, not a requirement
  board), coral arches spanning the curved path toward `(130, -62)` with legs
  planted outside the 5.5-unit path and its borders, plus a Ferris wheel,
  carousel and slides on the east side around the `(130, -62)` apron. All
  grounded at `y = 0`; optional animated rides in `Update(dt)`.
* **Zone 4 — Marine Harbor** (`Zone4Harbor.h/.cpp`, SE): wooden boardwalk and
  pier decking along `(105, 122)` → `(140, 152)` with pilings planted at `y = 0`,
  bait shack near the `(78, 78)` harbor plaza, cargo crane by the pier, moored
  boats and a submarine, and a lighthouse on the eastern outcrop at `(140, 108)`.
  Keep decks/props clear of road corridors; optional bobbing in `Update(dt)`.
* **Rocket Launch Pad** (`LaunchPad.h/.cpp`, north center): a tall cartoon rocket
  standing upright on the `(0, -136)` turnaround apron (r=16), with fins, nose
  cone and portholes grounded at `y = 0`; a launch tower on the rocket's
  **LEFT (west, `-X`) as seen facing north (`-Z`) along the spur**, with a
  grounded truss frame, service platforms and a gantry arm to the rocket; pad
  floodlights and colliders; optional idle/launch animation in `Update(dt)`.

### 4. Building a zone: API and pattern

1. Replace the placeholder header with a class mirroring `Zone2KrustyKrab.h`:

   ```cpp
   #pragma once
   #include <bb/SceneObject.h>
   #include <memory>
   #include <vector>

   namespace bb
   {
   class CollisionWorld;
   class LightSystem;

   class Zone1Residential
   {
   public:
       Zone1Residential(LightSystem& lights, CollisionWorld& collisions);
       const std::vector<std::unique_ptr<SceneObject>>& Objects() const { return objects_; }
       void Update(float dt); // optional: only if the zone animates

   private:
       std::vector<std::unique_ptr<SceneObject>> objects_;
   };
   } // namespace bb
   ```

2. In the `.cpp`, accumulate `geometry::MeshData` buckets **grouped by material**
   using the world-space helpers in `BikiniBottom/include/bb/Geometry.h`:
   `AppendBox`, `AppendSphere`, `AppendEllipsoid`, `AppendCylinder` (also cones
   when bottom/top radius differs), `AppendCone`, `AppendTorus`, `AppendRock`,
   `AppendFace`, `AppendQuad`, or the `Make*` shortcuts. Colors are per-vertex
   tints multiplied by the material texture, so bold cartoon colors work well
   on `materials::Wood()` / `Metal()` / `Coral()` and `materials::Flat(color)`.
   Then turn each non-empty bucket into a `SceneObject` at `glm::vec3(0.0f)`
   (the vertices already contain world coordinates):

   ```cpp
   objects_.push_back(std::make_unique<SceneObject>(
       std::move(wood), materials::Wood(), glm::vec3(0.0f), "Zone 1 Wood"));
   ```

3. Pick materials from `BikiniBottom/include/bb/Material.h`:
   `Sand()`, `Rock()`, `Trench()`, `Glass()`, `Mirror()`, `Wood()`, `Metal()`,
   `Coral()`, `Seaweed()`, `Road()`, `Bubble()`, `Flat(color, shininess, reflectivity)`,
   `Glow(color, intensity)`. `Material::texture` must be a key registered in
   `TextureManager::LoadAll` (`sand`, `rock`, `trench`, `pineapple`, `wood`,
   `metal`, `tile`, `road`, `coral`, `glass`, `caustics`, `bubble`, `seaweed`,
   `name_krusty_krab`, `name_chum_bucket`) or `TextureManager::Get` throws.
   `alpha < 1` selects the sorted transparent pass, `twoSided` disables backface
   culling (needed for awnings/thin planes), `receivesCaustics` and `emissive`
   control underwater lighting response. To add a new texture, drop an 8-bit
   RGBA PNG (stored-DEFLATE blocks work with or without ZLIB) in
   `BikiniBottom/assets/textures/`, register it in `TextureManager.cpp` (pass
   `repeat=false` for signs/nameplates), and extend `tools/generate_textures.py`
   or `tools/generate_nameplates.py` so it can be regenerated. For a textured
   nameplate/board, map board UVs `0..1` onto
   `materials::Flat({1,1,1}, 12.0f, 0.0f)` with `receivesCaustics = false` and
   a slight `emissive` like `{0.17f, 0.15f, 0.11f}` (see `BoardMaterial` in
   `Zone2KrustyKrab.cpp`).

4. Add local lights with `lights.AddPointLight({ {x, y, z}, color, range,
   intensity, true })`; `LightSystem` starts with 6 base lights and Zone 2 adds
   3, leaving 15 of `kMaxPointLights = 24`. `AddPointLight` throws at the cap.
   The sun is cool `{0.72, 0.94, 1.00}` from `{0.32, 0.90, 0.28}`; use warm or
   saturated point lights as zone accents. Fog is shallow turquoise
   `{0.10, 0.52, 0.70}` to deep indigo `{0.015, 0.10, 0.24}` with depth.

5. Register colliders with `collisions.Add(Collider{...})`: for world-space zone
   meshes set `shape = ColliderShape::AABB`, `center`, `halfExtents`,
   `radius = max(halfExtents.x, halfExtents.z)`, and a `tag` (see `AddCollider`
   in `Zone2KrustyKrab.cpp`). Alternatively use `World::AddObject(mesh,
   transparent, true)` for individually transformed objects, which derives an
   AABB from `object->position` and `object->scale`. Player capsule radius is
   `0.75`, height `2.0`; check the result with the `P` debug wireframe.

6. **Register the zone in `World` and CMake**:
   * Add `src/ZoneX.cpp` to `BB_SOURCES` and `include/bb/ZoneX.h` to
     `BB_HEADERS` in `BikiniBottom/CMakeLists.txt`, then re-run the CMake
     configure step so `compile_commands.json` (clangd) updates.
   * In `BikiniBottom/include/bb/World.h`, `#include <bb/ZoneX.h>` and add a
     member (e.g. `Zone1Residential zone1_;`).
   * In `BikiniBottom/src/World.cpp`, initialize it in `World::World()`'s
     initializer list passing `lights_, collisions_`, call `zoneX_.Update(dt)`
     in `World::Update` if it animates, and append its objects to `opaque` in
     `World::Render` (`for (const auto& object : zoneX_.Objects()) opaque.push_back(object.get());`).
     Objects with `material.IsTransparent()` should go into the `transparent`
     vector instead, so back-to-front sorting works.
   * Update this README and delete the placeholder comments from the finished
     header/source pair.

### 5. Verification checklist

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake --build BikiniBottom/build-mingw
cd BikiniBottom\build-mingw
.\BikiniBottom.exe
```

* `F1`–`F5` fast-travel to each zone; `1` Free Roam / `2` Orbit / `3` Driver's
  Seat, `WASD` + `Space`/`Q`, `F` pointer lock, `Shift` sprint.
* `P` collision wireframe, `L` lighting, `C` caustics, `B` skybox, `R` reset,
  `H` help. Inspect from above and at eye level: nothing floating or hanging,
  no geometry overlapping the asphalt/curbs/sand, no z-fighting, readable
  silhouettes in the underwater fog, and all props/colliders grounded at `y = 0`.
* Check `clangd --check` / build warnings are clean; `LightSystem::AddPointLight`
  and `TextureManager::Get` throw loudly on invalid keys or light overflow.

### 6. Standalone API appendix (exact signatures)

Everything below is taken from the current headers so a zone can be written
from this README alone. Zone code lives in `namespace bb` (geometry helpers in
`bb::geometry`) and uses `glm::vec2`/`glm::vec3` from the vendored GLM.

#### Vertex and geometry helpers (`include/oph/Vertex.h`, `BikiniBottom/include/bb/Geometry.h`)

```cpp
namespace oph {
struct Vertex {
    glm::vec3 position{ 0.0f };
    glm::vec3 normal{ 0.0f, 0.0f, 1.0f };
    glm::vec2 texCoord{ 0.0f };
    glm::vec3 color{ 1.0f };
};
}

namespace bb::geometry {
struct MeshData {
    std::vector<oph::Vertex> vertices;
    std::vector<GLuint> indices;
    std::size_t VertexCount() const;
    std::size_t IndexCount() const;
    bool Empty() const;
};

void AppendFace(MeshData&, const glm::vec3& a, const glm::vec3& b,
                const glm::vec3& c, const glm::vec3& d,
                const glm::vec3& normal, const glm::vec3& color,
                const glm::vec2& uvScale = { 1.0f, 1.0f });
void AppendBox(MeshData&, const glm::vec3& min, const glm::vec3& max,
               const glm::vec3& color, float uvTileSize = 2.0f);
void AppendSphere(MeshData&, const glm::vec3& center, float radius,
                  int rings, int sectors, const glm::vec3& color);
void AppendEllipsoid(MeshData&, const glm::vec3& center, const glm::vec3& radii,
                     int rings, int sectors, const glm::vec3& color);
void AppendCylinder(MeshData&, const glm::vec3& center, float bottomRadius,
                    float topRadius, float height, int sectors,
                    const glm::vec3& color, bool capBottom = true, bool capTop = true);
void AppendCone(MeshData&, const glm::vec3& center, float radius,
                float height, int sectors, const glm::vec3& color);
void AppendTorus(MeshData&, const glm::vec3& center, float majorRadius,
                 float minorRadius, int majorSegments, int minorSegments,
                 const glm::vec3& color);
void AppendRock(MeshData&, const glm::vec3& center, const glm::vec3& radii,
                int seed, const glm::vec3& color);
void AppendQuad(MeshData&, const glm::vec3& a, const glm::vec3& b,
                const glm::vec3& c, const glm::vec3& d,
                const glm::vec3& normal, const glm::vec3& color,
                const glm::vec2& uvScale = { 1.0f, 1.0f });

MeshData MakeBox(const glm::vec3& min, const glm::vec3& max, const glm::vec3& color);
MeshData MakeSphere(const glm::vec3& center, float radius, const glm::vec3& color);
MeshData MakeCylinder(const glm::vec3& center, float radius, float height, const glm::vec3& color);
MeshData MakeRock(const glm::vec3& center, const glm::vec3& radii, int seed, const glm::vec3& color);
MeshData MakePlane(float halfSize, int divisions, const glm::vec3& color, float uvTileSize);
}
```

Details that are easy to get wrong:

* `AppendFace`/`AppendQuad` emit triangles `a→b→c`, `a→c→d`. Order the corners
  counter-clockwise when viewed from the side `normal` points toward, or
  back-face culling (`glFrontFace(GL_CCW)`) hides the face. `uvScale` is
  **UV units per world unit** (`width * uvScale.x`), whereas `AppendBox`'s
  `uvTileSize` is **world units per tile** (it passes `1 / uvTileSize`).
* `AppendBox` takes two opposite corners `min`/`max`.
* `AppendCylinder` is centered vertically at `center.y` (a grounded cylinder of
  height `h` uses `center.y = h / 2`); `AppendCone` is a cylinder with
  `topRadius = 0`, `capBottom = true`, `capTop = false`.
* `AppendSphere`, `AppendEllipsoid`, `AppendRock` and `AppendTorus` take a
  **center**, not a base; lower their centers by their vertical radius so they
  do not hover above `y = 0`.

#### Materials, objects, colliders, lights, textures

```cpp
namespace bb {
struct Material {
    glm::vec3 color{ 1.0f, 1.0f, 1.0f };
    std::string texture;             // TextureManager key; "" = untextured
    float alpha = 1.0f;              // < 1 routes to the transparent pass
    float shininess = 28.0f;
    float reflectivity = 0.0f;
    glm::vec3 emissive{ 0.0f };
    bool twoSided = false;
    bool receivesCaustics = true;
    bool IsTransparent() const;      // alpha < 0.999f
};

namespace materials {
Material Sand();    Material Rock();     Material Trench();  Material Glass();
Material Mirror();  Material Wood();     Material Metal();   Material Coral();
Material Seaweed(); Material Road();     Material Bubble();
Material Flat(const glm::vec3& color, float shininess = 24.0f, float reflectivity = 0.0f);
Material Glow(const glm::vec3& color, float intensity = 1.0f);
}

class SceneObject {
public:
    SceneObject() = default;
    explicit SceneObject(geometry::MeshData data, Material material = {},
                         glm::vec3 position = { 0.0f }, std::string name = "SceneObject");
    virtual ~SceneObject();
    virtual void Update(float dt);
    virtual void Interact();
    void SetMesh(geometry::MeshData data);
    bool HasMesh() const;
    glm::mat4 ModelMatrix() const;
    glm::vec3 Position() const;

    Material material;
    glm::vec3 position{ 0.0f };
    glm::vec3 rotation{ 0.0f }; // degrees on X, Y, Z
    glm::vec3 scale{ 1.0f };
    bool visible = true;
    int colliderId = -1;
    std::string name;
};

enum class ColliderShape { AABB, Sphere };
struct Collider {
    ColliderShape shape = ColliderShape::AABB;
    glm::vec3 center{ 0.0f };
    glm::vec3 halfExtents{ 1.0f }; // AABB
    float radius = 1.0f;           // Sphere
    bool enabled = true;
    int objectId = -1;
    std::string tag;
    glm::vec3 Min() const;
    glm::vec3 Max() const;
    glm::vec3 SupportRadius() const;
};

class CollisionWorld {
public:
    int Add(const Collider& collider);
    const Collider* Get(int id) const;
    bool Overlaps(const Collider& probe, std::vector<int>* hits = nullptr) const;
    std::size_t Count() const;
};

struct PointLight {
    glm::vec3 position{ 0.0f };
    glm::vec3 color{ 1.0f, 0.9f, 0.7f };
    float range = 24.0f;
    float intensity = 1.0f;
    bool enabled = true;
};
class LightSystem {
public:
    int AddPointLight(const PointLight& light); // throws at kMaxPointLights = 24
    void SetPointLight(int id, const PointLight& light);
    void EnablePointLight(int id, bool enabled);
    void SetSun(const glm::vec3& directionTowardSun, const glm::vec3& color, float intensity);
    void Toggle();
};

class Texture {
public:
    Texture(const std::string& path, bool repeat = true, bool mipmap = true);
};
class TextureManager {
public:
    void LoadAll(const std::string& directory = "assets/textures");
    const Texture& Get(const std::string& name) const; // throws on unknown key
    bool Has(const std::string& name) const;
};
}
```

#### Exact `World` wiring

`BikiniBottom/include/bb/World.h` declares its members in this order; add a
zone member next to `zone2_` (constructor initializer order must match):

```cpp
TextureManager textures_;
Terrain terrain_;
WaterAtmosphere atmosphere_;
LightSystem lights_;
CollisionWorld collisions_;
Roads roads_;
Zone2KrustyKrab zone2_;
Zone1Residential zone1_;   // <-- add here
Renderer renderer_;
std::vector<std::unique_ptr<SceneObject>> opaqueObjects_;
std::vector<std::unique_ptr<SceneObject>> transparentObjects_;
std::unique_ptr<SceneObject> colliderDebug_;
```

`BikiniBottom/src/World.cpp`:

```cpp
World::World()
    : roads_(terrain_),
      zone2_(lights_, collisions_),
      zone1_(lights_, collisions_)   // <-- same order as the members above
{
    textures_.LoadAll();
}

void World::Update(float dt)
{
    atmosphere_.Update(dt, glm::vec3(0.0f, 20.0f, 0.0f));
    zone1_.Update(dt);   // only if the zone defines Update(float)
}
```

In `World::Render`, after `opaque.push_back(&roads_.SandEdges());`:

```cpp
for (const auto& object : zone1_.Objects()) opaque.push_back(object.get());
for (const auto& object : zone2_.Objects()) opaque.push_back(object.get());
```

If a zone has transparent objects (`material.alpha < 1`), split its loop so
alpha blending sorts correctly:

```cpp
for (const auto& object : zone1_.Objects())
{
    if (object->material.IsTransparent()) transparent.push_back(object.get());
    else opaque.push_back(object.get());
}
```

and update `opaque.reserve(...)` / `transparent.reserve(...)` accordingly. Add
both `src/ZoneX.cpp` and `include/bb/ZoneX.h` to `BB_SOURCES`/`BB_HEADERS` in
`BikiniBottom/CMakeLists.txt`, then re-run CMake configure.

#### Complete minimal zone (compiles against these headers)

`BikiniBottom/include/bb/Zone1Residential.h`:

```cpp
#pragma once

#include <bb/SceneObject.h>

#include <memory>
#include <vector>

namespace bb
{
class CollisionWorld;
class LightSystem;

class Zone1Residential
{
public:
    Zone1Residential(LightSystem& lights, CollisionWorld& collisions);

    const std::vector<std::unique_ptr<SceneObject>>& Objects() const { return objects_; }

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
};
} // namespace bb
```

`BikiniBottom/src/Zone1Residential.cpp` — one grounded rock house past the
west-most Zone 1 turnoff apron `(-83.06, 31.65)`, 14 units further along the
north normal so its ~5.8-unit footprint clears the apron and sand drifts:

```cpp
#include <bb/Zone1Residential.h>
#include <bb/CollisionWorld.h>
#include <bb/Geometry.h>
#include <bb/LightSystem.h>
#include <bb/Material.h>

namespace bb
{
Zone1Residential::Zone1Residential(LightSystem& lights, CollisionWorld& collisions)
{
    geometry::MeshData rock;
    geometry::MeshData wood;
    geometry::MeshData flat;
    geometry::MeshData glow;

    // PointOnMain(-85) + north * 40 = (-91.65, 20.60).
    const glm::vec3 home{ -91.65f, 0.0f, 20.60f };
    geometry::AppendCylinder(rock, { home.x, 1.0f, home.z }, 5.8f, 5.6f, 2.0f, 12,
                             { 0.82f, 0.88f, 0.96f });
    geometry::AppendBox(wood, { home.x - 4.0f, 2.0f, home.z - 3.6f },
                        { home.x + 4.0f, 6.5f, home.z + 3.6f },
                        { 1.00f, 0.78f, 0.56f }, 2.0f);
    geometry::AppendCone(flat, { home.x, 9.5f, home.z }, 5.8f, 7.0f, 12,
                         { 0.96f, 0.56f, 0.28f });
    geometry::AppendBox(wood, { home.x - 1.2f, 2.0f, home.z + 3.6f },
                        { home.x + 1.2f, 5.2f, home.z + 3.9f },
                        { 0.55f, 0.36f, 0.22f }, 1.0f);
    geometry::AppendBox(glow, { home.x - 2.8f, 3.4f, home.z + 3.66f },
                        { home.x - 1.8f, 4.8f, home.z + 3.92f },
                        glm::vec3(1.0f));

    objects_.push_back(std::make_unique<SceneObject>(
        std::move(rock), materials::Rock(), glm::vec3(0.0f), "Zone 1 Rock Base"));
    objects_.push_back(std::make_unique<SceneObject>(
        std::move(wood), materials::Wood(), glm::vec3(0.0f), "Zone 1 House Walls"));
    objects_.push_back(std::make_unique<SceneObject>(
        std::move(flat), materials::Flat({ 1.0f, 1.0f, 1.0f }),
        glm::vec3(0.0f), "Zone 1 Roof"));
    objects_.push_back(std::make_unique<SceneObject>(
        std::move(glow), materials::Glow({ 1.0f, 0.80f, 0.42f }, 0.85f),
        glm::vec3(0.0f), "Zone 1 Window Glow"));

    lights.AddPointLight({ { home.x, 5.0f, home.z + 5.5f },
                           { 1.0f, 0.80f, 0.45f }, 26.0f, 1.0f, true });

    Collider c;
    c.shape = ColliderShape::AABB;
    c.center = { home.x, 6.5f, home.z };
    c.halfExtents = { 5.8f, 6.5f, 5.8f };
    c.radius = glm::max(c.halfExtents.x, c.halfExtents.z);
    c.tag = "Rock House";
    collisions.Add(c);
}
} // namespace bb
```

#### Adding a new nameplate texture

`BikiniBottom/tools/generate_nameplates.py` writes 8-bit RGBA PNGs with stored
(uncompressed) DEFLATE blocks via `stored_deflate`, so the in-engine PNG loader
works with or without ZLIB. Add an entry to its `NAMEPLATES` dict, e.g.
`"name_park": ("REEF PARK", (255, 110, 160))`, re-run it to write
`assets/textures/name_park.png`, then add `"name_park"` to `kNameplates[]` in
`BikiniBottom/src/TextureManager.cpp` (loaded with `repeat=false`). Map the
nameplate quad's UVs to `0..1` and use the `BoardMaterial` settings from
section 4 step 3.

---

Small, reusable OpenGL 3.3 helper library extracted from the 3D hand-fan project.
It wraps the boilerplate (buffers, vertex layouts, shaders, camera, input) in RAII
classes so every new project starts with a clean main loop instead of copy-pasted
`glGen*` calls.

```cpp
#include <oph/Camera.h>
#include <oph/Controls.h>
#include <oph/Mesh.h>
#include <oph/Shader.h>
```

---

## What's inside

| Class | File | Replaces | Purpose |
| --- | --- | --- | --- |
| `oph::Vertex` | `Vertex.h` | project `Vertex` | Standard interleaved vertex (pos / normal / uv / color) |
| `oph::VBO` | `VBO.h` | project `VBO` | Vertex buffer (RAII, move-only, bounds-checked update) |
| `oph::EBO` | `EBO.h` | project `EBO` | Index buffer (RAII, move-only) |
| `oph::VAO` | `VAO.h` | project `VAO` | Attribute layout + EBO binding |
| `oph::Mesh` | `Mesh.h` | project `Mesh` | VAO+VBO+EBO bundle with `Draw()` and dynamic updates |
| `oph::Shader` | `Shader.h` | project `shaderClass` | Compiles/links GLSL, cached uniform setters, throws on errors |
| `oph::Camera` | `Camera.h` | project `Camera` | Orbit camera (yaw/pitch/distance) with configurable projection |
| `oph::SmoothValue` | `SmoothValue.h` | project `FanController` | Generic exponential smoothing (target/current value) |
| `oph::Controls` | `Controls.h` | project `Controls` | GLFW mouse/keyboard gluing for the camera |

Design rules:

* **RAII** — destructors delete the GL objects; explicit `Delete()` is optional.
* **Move-only** — copying a `VBO`/`Mesh`/`Shader` would duplicate handles; moves transfer ownership.
* **Fail loudly** — shader/file errors and invalid buffer writes throw exceptions with a useful message.
* **Namespaced** — everything is in `oph`, so it cannot collide with your classes.
* **No hidden state** — `Controls` does not touch `glfwSetWindowUserPointer`, and the renderer never changes
  global GL state except the objects it owns.

---

## Requirements

* Windows x64, with either MSVC or the MSYS2 UCRT64 MinGW toolchain (no Visual Studio needed).
* CMake 3.20 or newer (optional if you wire the sources into a `.vcxproj` manually).
* GLFW: provided by the MSYS2 package `mingw-w64-ucrt-x86_64-glfw`, or the vendored
  `third_party/lib/glfw3.lib` for MSVC. GLAD and GLM are **vendored** in `third_party/`.
* OpenGL 3.3 core context (the example requests it).

CMake prefers a system `glfw3` package (`find_package(glfw3)`) and falls back to the
vendored `glfw3.lib` on MSVC. `find_package(OpenGL)` supplies `opengl32`.

---

## Build and run the example

### Without Visual Studio — MSYS2 UCRT64 + Ninja (tested)

Install MSYS2, then from an **MSYS2 UCRT64** shell (or PowerShell with
`C:\msys64\ucrt64\bin` on `PATH`):

```powershell
# One-time tool install (MSYS2 shell):
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw

# Configure once, then rebuild + run after any code change:
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON `
    -DCMAKE_C_COMPILER="C:/msys64/ucrt64/bin/gcc.exe" `
    -DCMAKE_CXX_COMPILER="C:/msys64/ucrt64/bin/g++.exe"
cmake --build build-mingw

cd build-mingw\example
.\oph_example.exe
```

`cmake --build build-mingw` only recompiles changed sources and recopies the shaders
next to the executable. Keep `C:\msys64\ucrt64\bin` on `PATH` when running so
`glfw3.dll` is found.

For Zed / clangd (or any clangd-based editor), the `.clangd` file in this
directory points at `BikiniBottom/build-mingw/compile_commands.json` and sets
`CompileFlags.Compiler: C:/msys64/ucrt64/bin/g++.exe`, so clangd never falls back
to the MSVC target and cannot pick up a stale GCC version's `-isystem` paths.
`--query-driver=**/*g++*,**/*gcc*` (in `.zed/settings.json`) discovers the
installed MinGW system headers dynamically, and `lsp.clangd.binary.environment.PATH`
includes `C:\msys64\ucrt64\bin` so the driver can run. In another editor, pass the
same `--query-driver` argument and add `C:\msys64\ucrt64\bin` to its clangd PATH.
Re-run the `cmake -S ...` configure step if you change compiler flags or add files.

### With Visual Studio (MSVC)

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release

cd build\example\Release
.\oph_example.exe
```

Or open `build/opengl_helper_classes.sln` in Visual Studio, select `oph_example`
as the startup project and press F5. The debugger's working directory is set to
the executable folder, and the shader files are copied there after each build.

Example controls:

| Input | Action |
| --- | --- |
| Left drag | Orbit |
| Right drag | Pan |
| Arrow keys | Pan |
| Scroll | Zoom |
| Space | Toggle tilt animation (`SmoothValue`) |
| L | Toggle lighting |
| R | Reset camera |
| Esc | Exit |

---

## Use it in another project

### Option A — `add_subdirectory` (recommended)

Put this repository next to (or inside) your project, then:

```cmake
add_subdirectory(external/opengl-helper-classes)

add_executable(MyGame src/main.cpp)
target_link_libraries(MyGame PRIVATE oph::oph)   # includes, deps and glad come with it
```

```cpp
#include <oph/Camera.h>
#include <oph/Controls.h>
#include <oph/Mesh.h>
#include <oph/Shader.h>
```

### Option B — FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    oph
    GIT_REPOSITORY https://github.com/YOUR_NAME/opengl-helper-classes.git
    GIT_TAG v1.0.0
)
FetchContent_MakeAvailable(oph)

target_link_libraries(MyGame PRIVATE oph::oph)
```

### Option C — Visual Studio project, sources included

1. Add these include directories:
   * `<repo>\include`
   * `<repo>\third_party\include`
2. Add all `src\*.cpp` and `third_party\glad.c` to the project
   (or link a prebuilt `oph.lib`, see below).
3. Link `third_party\lib\glfw3.lib` and `opengl32.lib`.
4. Use **x64**, C++17 or newer.
5. Define `GLFW_INCLUDE_NONE` (or always include `<glad/glad.h>` before `<GLFW/glfw3.h>`).

If you build the library once with CMake, you can instead link `build\Release\oph.lib`
(or the Debug build for a Debug project) and skip adding the `.cpp` files.
`oph.lib` already contains GLAD — do **not** also compile your own `glad.c`, or you
will get duplicate symbols. If you prefer to provide GLAD yourself, configure with
`-DOPH_BUNDLE_GLAD=OFF`.

> **GLFW/GLM headers:** linking `oph` also exposes the vendored GLFW/GLM include
> directories, so you only need to link `oph::oph`.

---

## 60-second tutorial

The complete version is `example/main.cpp`; this is the shape of every program
using the library:

```cpp
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <oph/Camera.h>
#include <oph/Controls.h>
#include <oph/Mesh.h>
#include <oph/Shader.h>

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1000, 800, "Demo", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    gladLoadGL();
    glEnable(GL_DEPTH_TEST);

    {
        // GL objects must die while the context is still alive.
        oph::Shader shader("shaders/basic.vert", "shaders/basic.frag");

        std::vector<oph::Vertex> vertices = { /* ... */ };
        std::vector<GLuint> indices = { /* ... */ };
        oph::Mesh mesh(vertices, indices);

        oph::Camera camera;
        oph::Controls controls(window, camera);
        controls.SetKeyHandler([&](int key, int action, int)
        {
            if (action == GLFW_PRESS && key == GLFW_KEY_R)
            {
                camera.Reset();
            }
        });

        double previous = glfwGetTime();
        while (!glfwWindowShouldClose(window))
        {
            const double now = glfwGetTime();
            const float dt = static_cast<float>(now - previous);
            previous = now;

            controls.Update(dt);

            int width = 0, height = 0;
            glfwGetFramebufferSize(window, &width, &height);
            const float aspect = height > 0 ? static_cast<float>(width) / height : 1.0f;

            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            shader.Activate();
            shader.SetMat4("uModel", glm::mat4(1.0f));
            shader.SetMat4("uView", camera.View());
            shader.SetMat4("uProjection", camera.Projection(aspect));

            mesh.Draw();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    } // shader + mesh destructors run here, context still alive

    glfwDestroyWindow(window);
    glfwTerminate();
}
```

**Golden order for a custom mesh** (what `Mesh::SetData` does for you):

```
vao.Bind()
vbo.SetData(vertices)
ebo.SetData(indices)          // while the VAO is bound!
vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, position))
vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, normal))
vao.LinkAttrib(vbo, 2, 2, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, texCoord))
vao.LinkAttrib(vbo, 3, 3, GL_FLOAT, sizeof(Vertex), offsetof(Vertex, color))
vao.Unbind()
```

---

## Class reference

### `Vertex`

```cpp
struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::vec3 color;
};
```

Matches these shader inputs:

```glsl
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aColor;
```

`sizeof(Vertex)` is 44 bytes. Always describe attributes with `sizeof(Vertex)`
and `offsetof(Vertex, field)`.

### `VBO`

```cpp
oph::VBO vbo;                                   // generate only
oph::VBO vbo(data, byteCount);                  // generate + upload (GL_STATIC_DRAW)
oph::VBO vbo(data, byteCount, GL_DYNAMIC_DRAW); // rewritten often

vbo.SetData(data, byteCount, usage);            // glBufferData: replaces storage
vbo.Update(data, byteCount);                    // glBufferSubData at offset 0
vbo.Update(data, byteCount, offsetInBytes);     // partial update
vbo.Bind();                                     // GL_ARRAY_BUFFER
oph::VBO::Unbind();
```

* `Update` throws `std::out_of_range` if the write exceeds the allocation.
* Usage hints: `GL_STATIC_DRAW` (built once), `GL_DYNAMIC_DRAW` (per-frame),
  `GL_STREAM_DRAW` (every frame, throw-away).

### `EBO`

```cpp
oph::EBO ebo(indices.data(), indexCount * sizeof(GLuint));
ebo.SetData(indices.data(), byteCount, GL_STATIC_DRAW);
ebo.Bind();       // GL_ELEMENT_ARRAY_BUFFER — only meaningful with a VAO bound
```

### `VAO`

```cpp
oph::VAO vao;
vao.Bind();
vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, sizeof(oph::Vertex),
               reinterpret_cast<const void*>(offsetof(oph::Vertex, position)));
vao.Unbind();
```

`LinkAttrib` binds the VBO, describes the attribute, enables it and restores the
global array-buffer binding. The VAO must be bound first.

### `Mesh`

```cpp
oph::Mesh mesh(vertices, indices);                    // static
oph::Mesh mesh(vertices, indices, GL_DYNAMIC_DRAW);   // animated
mesh.UpdateVertices(newVertices);                     // exact same vertex count
mesh.Draw();                                          // indexed triangles
```

* `Draw()` is a no-op until valid data has been uploaded.
* `UpdateVertices` throws if the vertex count changed.
* `Mesh` is move-only; `std::vector<oph::Mesh>` works, copying does not.
* Destructor deletes the GL objects; `Delete()` is optional.

### `Shader`

```cpp
oph::Shader shader("shaders/basic.vert", "shaders/basic.frag");
shader.Activate();                      // glUseProgram — required before uniforms
shader.SetMat4("uModel", model);
shader.SetVec3("uLightPosition", { 3, 4, 5 });
shader.SetBool("uLighting", true);
shader.SetInt("uMode", 2);
shader.SetFloat("uTime", seconds);
shader.SetMat3("uNormalMatrix", normalMatrix);
```

* Uniform locations are looked up once and cached.
* A missing uniform returns `-1`; GL ignores it, so optional uniforms are safe.
* Compile/link errors and unreadable files throw `std::runtime_error` with the driver log.
* The vertex and fragment stages are the only two stages supported.

### `Camera`

```cpp
oph::Camera camera;
camera.Orbit(dx * 0.007f, -dy * 0.007f);   // left drag
camera.Pan(-dx * 0.006f, dy * 0.006f);     // right drag
camera.Zoom(-scroll * 0.35f);              // wheel
camera.Reset();

glm::mat4 view = camera.View();
glm::mat4 proj = camera.Projection(width / static_cast<float>(height));
```

Defaults: yaw `0`, pitch `0.12`, distance `7.2`, target `(0, 0.62, 0)`,
45° FOV, near `0.1`, far `100`, distance `3.5…14`.

Configuration:

```cpp
camera.SetTarget({ 0.0f, 1.0f, 0.0f });
camera.SetDistance(5.0f);
camera.SetYawPitch(glm::radians(35.0f), glm::radians(20.0f));
camera.SetFov(60.0f);
camera.SetClipPlanes(0.05f, 250.0f);
camera.SetDistanceLimits(1.0f, 40.0f);
camera.SetPitchLimits(glm::radians(-60.0f), glm::radians(60.0f));
```

### `SmoothValue` (the generic “Controller”)

```cpp
oph::SmoothValue value(110.0f, 6.0f);  // initial value, smoothing rate
value.SetRange(6.0f, 150.0f);          // optional clamp
value.SetTarget(150.0f);               // e.g. “open”

float v = value.Update(deltaTime);     // call once per frame
```

`Update` moves `current` toward `target` by `1 - exp(-rate * dt)` of the remaining
distance, so the animation speed is independent of frame rate. When the gap is
below `0.01` the value snaps to the target. `rate <= 0` snaps immediately.

This is exactly the fan controller generalized:

```cpp
// FanController                    // SmoothValue
openingAngle(110.0f)                // SmoothValue opening(110.0f);
Open() { target = 150; }            // opening.SetTarget(150.0f);
Close() { target = 6; }             // opening.SetTarget(6.0f);
Increase(5) { target += 5; }        // opening.SetTarget(opening.Target() + 5.0f);
Update(dt)                          // opening.Update(dt);
OpeningAngle()                      // opening.Value();
```

### `Controls`

```cpp
oph::Controls controls(window, camera);

controls.SetKeyHandler([&](int key, int action, int mods)
{
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_SPACE) { /* ... */ }
});

// once per frame, after polling events:
controls.Update(deltaTime);
```

Built in: left-drag orbit, right-drag pan, wheel zoom, arrow-key pan, Esc to close.

Configuration:

```cpp
controls.SetOrbitSensitivity(0.007f);
controls.SetPanSensitivity(0.006f);
controls.SetZoomSensitivity(0.35f);
controls.SetPanSpeed(2.2f);
controls.SetCloseOnEscape(false);   // handle Esc yourself
controls.SetEnabled(false);         // temporarily ignore all input
```

`Controls` uses an internal window-to-instance registry instead of the GLFW user
pointer, so your application can still use `glfwSetWindowUserPointer` for its own state.

---

## Cookbook

### Animated mesh

```cpp
std::vector<oph::Vertex> vertices = /* ... */;
std::vector<GLuint> indices = /* ... */;

oph::Mesh mesh(vertices, indices, GL_DYNAMIC_DRAW);

// each frame:
for (auto& vertex : vertices)
{
    vertex.position = Animate(vertex.position, time);
}
mesh.UpdateVertices(vertices);
mesh.Draw();
```

### Several objects, one mesh

```cpp
for (const auto& transform : transforms)
{
    shader.SetMat4("uModel", transform);
    mesh.Draw();
}
```

`Mesh::Draw()` only binds the VAO and issues the draw call; the shader and
uniforms stay active.

### Per-object uniforms

```cpp
shader.Activate();
shader.SetVec3("uTint", { 1.0f, 0.4f, 0.2f });
shader.SetMat4("uModel", model);
shader.SetMat4("uView", camera.View());
shader.SetMat4("uProjection", camera.Projection(aspect));
mesh.Draw();
```

### Custom vertex layouts (no `Vertex` struct)

Use `VAO`/`VBO`/`EBO` directly when your data is not `oph::Vertex`:

```cpp
oph::VAO vao;
oph::VBO vbo(data, byteCount);
oph::EBO ebo(indices, indexByteCount);

vao.Bind();
ebo.Bind();  // captured by the VAO
vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, stride, offsetOfPosition);
vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, stride, offsetOfNormal);
vao.Unbind();
```

### App-specific input

```cpp
controls.SetKeyHandler([&](int key, int action, int mods)
{
    if (action == GLFW_PRESS && key == GLFW_KEY_L)
    {
        lighting = !lighting;
    }
});
```

Arrow keys are polled by `Controls::Update`; the key handler also receives them,
so ignore them there.

---

## Gotchas

| Symptom | Cause / fix |
| --- | --- |
| Black window | Shader file path wrong (`resources/...` / `shaders/...` relative to CWD) or a compile error — the constructor now throws with the exact log |
| Nothing draws | `Mesh` not valid, or no VAO bound (use `Mesh::Draw`) |
| Garbage triangles | EBO not bound while the VAO was bound, or wrong attribute offsets |
| GL errors on exit | GL objects destroyed after `glfwDestroyWindow`/`glfwTerminate`; keep them in an inner scope |
| Duplicate GLAD symbols | App also compiles `glad.c` while `oph` bundles it; remove one or use `-DOPH_BUNDLE_GLAD=OFF` |
| GLFW includes `GL/gl.h` and conflicts with glad | Define `GLFW_INCLUDE_NONE` (CMake target does this automatically) |
| `Mesh::UpdateVertices` throws | New vertex array has a different count than the last `SetData` |
| Camera does nothing | `Controls` disabled, or input callbacks overwritten by another input library |
| Link errors on Win32 | The vendored `glfw3.lib` is x64; build for x64 |

---

## Migrating from the 3D hand-fan project

| Old | New |
| --- | --- |
| `#include"VAO.h"` | `#include <oph/VAO.h>` |
| `class Shader` in `shaderClass.h` | `oph::Shader` in `Shader.h` |
| `Shader::compileErrors` | automatic exceptions in the constructor |
| `Mesh::Delete()` everywhere | automatic (RAII), `Delete()` still available |
| `FanShader` + `SetMatrices` | `oph::Shader` + `SetMat4("uModel", ...)` etc. |
| `FanController` | `oph::SmoothValue` |
| `Controls(window, camera, fan, lighting)` | `Controls(window, camera)` + `SetKeyHandler` |
| `Texture` | **not included** — texture loading needs stb_image; copy it from the fan project or add your own |
| `glad.c` in the app | comes with `oph` by default |

The fan-specific geometry (`Fan`, `FanGeometry`) is intentionally not part of this
library; it is application code, not reusable plumbing.

---

## License

MIT for the helper classes. See `LICENSE`.

Vendored third-party components keep their own licenses — see `third_party/README.md`.
