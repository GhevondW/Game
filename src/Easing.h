#ifndef _EASING_H_
#define _EASING_H_

#include <SFML/System/Vector2.hpp>
#include <algorithm>

namespace game
{
    // Easing functions operate on a normalized time t in [0, 1] and return a
    // normalized, eased progress (usually also in [0, 1], some overshoot).
    using EasingFn = float (*)(float);

    inline float Clamp01(float t)
    {
        return t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
    }

    inline float Lerp(float a, float b, float t)
    {
        return a + (b - a) * t;
    }

    inline sf::Vector2f Lerp(sf::Vector2f a, sf::Vector2f b, float t)
    {
        return { Lerp(a.x, b.x, t), Lerp(a.y, b.y, t) };
    }

    inline float EaseLinear(float t) { return t; }

    inline float EaseOutQuad(float t)
    {
        t = Clamp01(t);
        return 1.f - (1.f - t) * (1.f - t);
    }

    inline float EaseInQuad(float t)
    {
        t = Clamp01(t);
        return t * t;
    }

    inline float EaseOutCubic(float t)
    {
        t = Clamp01(t);
        const float f = 1.f - t;
        return 1.f - f * f * f;
    }

    // Overshoots slightly past 1.0 then settles - gives a lively "pop".
    inline float EaseOutBack(float t)
    {
        t = Clamp01(t);
        const float c1 = 1.70158f;
        const float c3 = c1 + 1.f;
        const float f = t - 1.f;
        return 1.f + c3 * f * f * f + c1 * f * f;
    }
}

#endif // !_EASING_H_
