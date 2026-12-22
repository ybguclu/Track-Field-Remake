
#include "Animation.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

bool Animation::Initialize()
{
    decltype(m_frames) loadedFrames;

    UINT maxWidth = 0;
    UINT maxHeight = 0;

    for (std::size_t i = 0;
        i < loadedFrames.size();
        ++i)
    {
        auto frame =
            std::make_unique<Gdiplus::Bitmap>(
                Config::KosucuFiles[i]
            );

        if (frame->GetLastStatus() != Gdiplus::Ok)
        {
            OutputDebugStringW(
                L"HATA: Kosucu dosyasi yuklenemedi: "
            );

            OutputDebugStringW(
                Config::KosucuFiles[i]
            );

            OutputDebugStringW(L"\n");

            return false;
        }

        const UINT width = frame->GetWidth();
        const UINT height = frame->GetHeight();

        if (width == 0 || height == 0)
        {
            OutputDebugStringW(
                L"HATA: Kosucu kare boyutu gecersiz.\n"
            );

            return false;
        }

        maxWidth = (std::max)(maxWidth, width);
        maxHeight = (std::max)(maxHeight, height);

        loadedFrames[i] = std::move(frame);

        OutputDebugStringW(L"BASARILI: ");

        OutputDebugStringW(
            Config::KosucuFiles[i]
        );

        OutputDebugStringW(L"\n");
    }

    m_frames = std::move(loadedFrames);

    m_canvasWidth = maxWidth;
    m_canvasHeight = maxHeight;

    Reset();

    OutputDebugStringW(
        L"BASARILI: Kosucu animasyonu 8/8 yuklendi.\n"
    );

    return true;
}


void Animation::Update(double deltaTime)
{
    if (!std::isfinite(deltaTime) ||
        deltaTime <= 0.0)
    {
        return;
    }

    SetTime(m_elapsed + deltaTime);
}

void Animation::SetTime(double seconds)
{
    if (!std::isfinite(seconds) ||
        seconds < 0.0)
    {
        return;
    }

    static_assert(Config::KosucuFrameRate > 0.0);

    constexpr double cycleDuration =
        static_cast<double>(
            Config::KosucuFrameCount
            ) / Config::KosucuFrameRate;

    m_elapsed = std::fmod(
        seconds,
        cycleDuration
    );

    const std::size_t frameIndex =
        static_cast<std::size_t>(
            m_elapsed * Config::KosucuFrameRate
            );

    m_currentFrame = (std::min)(
        frameIndex,
        m_frames.size() - 1
        );
}


void Animation::Reset()
{
    m_currentFrame = 0;
    m_elapsed = 0.0;
}

bool Animation::Draw(
    Gdiplus::Graphics& graphics,
    float centerX,
    float bottomY,
    float maxWidth,
    float maxHeight) const
{
    if (m_canvasWidth == 0 ||
        m_canvasHeight == 0 ||
        maxWidth <= 0.0f ||
        maxHeight <= 0.0f)
    {
        return false;
    }

    const auto& frame = m_frames[m_currentFrame];

    if (!frame)
        return false;

    // Tum animasyon kareleri icin ortak olcek

    const float scaleX =
        maxWidth / static_cast<float>(m_canvasWidth);

    const float scaleY =
        maxHeight / static_cast<float>(m_canvasHeight);

    const float scale =
        (std::min)(scaleX, scaleY);

    const float drawWidth =
        static_cast<float>(
            frame->GetWidth()
            ) * scale;

    const float drawHeight =
        static_cast<float>(
            frame->GetHeight()
            ) * scale;

    // Alt merkez noktasina hizala

    const float positionX =
        centerX - drawWidth / 2.0f;

    const float positionY =
        bottomY - drawHeight;

    const Gdiplus::RectF destination(
        positionX,
        positionY,
        drawWidth,
        drawHeight
    );

    graphics.SetCompositingMode(
        Gdiplus::CompositingModeSourceOver
    );

    graphics.SetInterpolationMode(
        Gdiplus::InterpolationModeBilinear
    );

    return graphics.DrawImage(
        frame.get(),
        destination
    ) == Gdiplus::Ok;
}

std::size_t Animation::GetCurrentFrame() const noexcept
{
    return m_currentFrame;
}
