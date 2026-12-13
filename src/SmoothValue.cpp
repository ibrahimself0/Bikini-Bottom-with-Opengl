#include <oph/SmoothValue.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace oph
{
SmoothValue::SmoothValue(float initialValue, float rate)
    : current_(initialValue), target_(initialValue), rate_(rate)
{
}

void SmoothValue::SetTarget(float target)
{
    target_ = Clamp(target);
}

void SmoothValue::SnapTo(float value)
{
    current_ = Clamp(value);
    target_ = current_;
}

void SmoothValue::SetRange(float minValue, float maxValue)
{
    if (maxValue < minValue)
    {
        std::swap(minValue, maxValue);
    }
    minValue_ = minValue;
    maxValue_ = maxValue;
    hasRange_ = true;

    current_ = Clamp(current_);
    target_ = Clamp(target_);
}

void SmoothValue::ClearRange()
{
    hasRange_ = false;
}

float SmoothValue::Update(float deltaTime)
{
    if (deltaTime <= 0.0f)
    {
        return current_;
    }

    if (rate_ <= 0.0f)
    {
        current_ = target_;
        return current_;
    }

    const float blend = 1.0f - std::exp(-rate_ * deltaTime);
    current_ += (target_ - current_) * blend;

    if (std::fabs(target_ - current_) < snapEpsilon_)
    {
        current_ = target_;
    }

    return current_;
}

bool SmoothValue::IsSettled(float epsilon) const
{
    return std::fabs(target_ - current_) < epsilon;
}

float SmoothValue::Clamp(float value) const
{
    if (!hasRange_)
    {
        return value;
    }
    return std::clamp(value, minValue_, maxValue_);
}
} // namespace oph
