#pragma once

#include <bb/SceneObject.h>

#include <memory>
#include <vector>

namespace bb
{
// Multi-line wooden requirement signs placed beside each zone's roadside
// entrance. Text and plank grain are baked into PNGs by tools/generate_signs.py.
class ZoneSigns
{
public:
    ZoneSigns();

    const std::vector<std::unique_ptr<SceneObject>>& Boards() const { return boards_; }
    const SceneObject& Frames() const { return *frames_; }

private:
    std::vector<std::unique_ptr<SceneObject>> boards_;
    std::unique_ptr<SceneObject> frames_;
};
} // namespace bb
