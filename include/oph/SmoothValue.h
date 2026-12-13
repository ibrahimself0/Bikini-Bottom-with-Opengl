#pragma once

namespace oph
{
// Frame-rate-independent exponential smoothing of a single float.
//
// This is the general-purpose version of the project's FanController:
// the value eases toward a target instead of snapping to it.
//
//     SmoothValue opening(110.0f, 6.0f);
//     opening.SetRange(6.0f, 150.0f);
//     opening.SetTarget(150.0f);            // "open"
//     each frame: float angle = opening.Update(deltaTime);
class SmoothValue
{
public:
    explicit SmoothValue(float initialValue = 0.0f, float rate = 6.0f);

    // Sets the target to move toward (clamped to the optional range).
    void SetTarget(float target);
    // Snaps current and target immediately.
    void SnapTo(float value);

    // 1 - exp(-rate * dt) of the remaining distance is covered each update.
    // Larger rate = faster. rate <= 0 snaps instantly.
    void SetRate(float rate) { rate_ = rate; }

    // Optional clamp applied to values and targets.
    void SetRange(float minValue, float maxValue);
    void ClearRange();

    // Advances the animation and returns the new current value.
    float Update(float deltaTime);

    float Value() const { return current_; }
    float Target() const { return target_; }
    bool IsSettled(float epsilon = 0.01f) const;

private:
    float Clamp(float value) const;

    float current_ = 0.0f;
    float target_ = 0.0f;
    float rate_ = 6.0f;
    float snapEpsilon_ = 0.01f;
    bool hasRange_ = false;
    float minValue_ = 0.0f;
    float maxValue_ = 0.0f;
};
} // namespace oph
