
#pragma once

#include <Windows.h>
#include <gdiplus.h>

#include <array>
#include <memory>
#include <cstddef>

#include "Config.hpp"

class Animation
{
public:
    bool Initialize();

    void Update(double deltaTime);

    void SetTime(double seconds);

    void Reset();

    bool Draw(
        Gdiplus::Graphics& graphics,
        float centerX,
        float bottomY,
        float maxWidth,
        float maxHeight
    ) const;

    std::size_t GetCurrentFrame() const noexcept;

private:
    std::array<
        std::unique_ptr<Gdiplus::Bitmap>,
        Config::KosucuFrameCount
    > m_frames;

    std::size_t m_currentFrame = 0;

    double m_elapsed = 0.0;

    UINT m_canvasWidth = 0;
    UINT m_canvasHeight = 0;
};
