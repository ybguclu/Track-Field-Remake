
#include "Intro.hpp"
#include "Config.hpp"

#include <algorithm>
#include <utility>
#include <cmath>

bool Intro::Initialize()
{
    auto logo = std::make_unique<Gdiplus::Bitmap>(
        Config::LogoPath
    );

    if (logo->GetLastStatus() != Gdiplus::Ok)
    {
        OutputDebugStringW(
            L"HATA: Assets/Images/Logo.png yuklenemedi.\n"
        );

        return false;
    }

    if (logo->GetWidth() == 0 ||
        logo->GetHeight() == 0)
    {
        OutputDebugStringW(
            L"HATA: Logo boyutlari gecersiz.\n"
        );

        return false;
    }

    m_logo = std::move(logo);

    OutputDebugStringW(
        L"BASARILI: Logo.png yuklendi.\n"
    );

    // Kosucu animasyonunu baslat

    if (!m_kosucu.Initialize())
        return false;

    // Kosucu hareketini sifirla

    m_kosucuTravel = 0.0;

    return true;
}



bool Intro::StartAudio()
{
    m_timelineSeconds = 0.0;

    m_musicDuration = 0.0;

    m_kosucuTravel = 0.0;

    m_kosucu.Reset();

    m_timelineState =
        IntroTimeline::Evaluate(0.0, false);

    return m_audio.Play(
        Config::IntroMusicPath
    );
}


bool Intro::TryGetAudioPosition(
    double& seconds) const
{
    return m_audio.TryGetPositionSeconds(
        seconds
    );
}

bool Intro::TryGetAudioDuration(
    double& seconds) const
{
    return m_audio.TryGetDurationSeconds(
        seconds
    );
}




void Intro::Update(double deltaTime)
{
    if (!std::isfinite(deltaTime) ||
        deltaTime < 0.0)
    {
        return;
    }

    static_assert(Config::KosucuMoveSpeed > 0.0);

    // 1. Ses oynatma durumunu al

    const AudioPlaybackState audioState =
        m_audio.GetPlaybackState();

    const bool playbackEnded =
        audioState == AudioPlaybackState::Ended;

    // 2. Muzik suresini bir defa ogren

    if (m_musicDuration <= 0.0 &&
        (audioState == AudioPlaybackState::Playing ||
            playbackEnded))
    {
        double duration = 0.0;

        if (m_audio.TryGetDurationSeconds(duration) &&
            duration > 0.0)
        {
            m_musicDuration = duration;
        }
    }

    const double musicDuration =
        m_musicDuration > 0.0
        ? m_musicDuration
        : Config::IntroDurationFallback;

    // 3. Muzik zamanini guncelle

    if (audioState == AudioPlaybackState::Playing)
    {
        double musicPosition = 0.0;

        if (m_audio.TryGetPositionSeconds(
            musicPosition))
        {
            m_timelineSeconds = (std::max)(
                m_timelineSeconds,
                musicPosition
                );
        }
    }

    else if (playbackEnded)
    {
        m_timelineSeconds = (std::max)(
            m_timelineSeconds,
            musicDuration
            );
    }
    else if (
        audioState == AudioPlaybackState::Idle ||
        audioState == AudioPlaybackState::Failed)
    {
        m_timelineSeconds += deltaTime;
    }

    // 4. Timeline durumunu hesapla

    m_timelineState =
        IntroTimeline::Evaluate(
            m_timelineSeconds,
            playbackEnded
        );

    if (!m_timelineState.kosucuVisible)
    {
        m_kosucu.Reset();
        m_kosucuTravel = 0.0;

        return;
    }

    // 5. Hareket alani

    constexpr double outsideMargin =
        static_cast<double>(
            Config::KosucuMaxWidth
            ) / 2.0 +
        Config::KosucuOutsideMargin;

    constexpr double travelDistance =
        1.0 + outsideMargin * 2.0;

    // 6. Hedef konumu hesapla

    constexpr double stopPosition =
        Config::KosucuMoveRight
        ? Config::KosucuStopX
        : 1.0 - Config::KosucuStopX;

    constexpr double stopDistance =
        stopPosition + outsideMargin;

    constexpr double firstStopTime =
        stopDistance / Config::KosucuMoveSpeed;

    constexpr double lapDuration =
        travelDistance / Config::KosucuMoveSpeed;

    // 7. Muzik bitmeden onceki son gecisi bul

    const double availableTime =
        musicDuration -
        Config::KosucuStartSeconds -
        Config::KosucuStopBeforeEnd;

    double stopTime = firstStopTime;

    if (availableTime >= firstStopTime)
    {
        const double completedLaps =
            std::floor(
                (availableTime - firstStopTime) /
                lapDuration
            );

        stopTime =
            firstStopTime +
            completedLaps * lapDuration;
    }

    // 8. Son konuma gelindiyse hareketi durdur

    const double kosucuTime =
        m_timelineState.kosucuSeconds;

    if (kosucuTime >= stopTime)
    {
        // Kosucuyu secilen noktada sabitle

        m_kosucuTravel = stopDistance;

        // Bacak animasyonunu da durdur

        m_kosucu.SetTime(stopTime);
    }
    else
    {
        // Normal kosma animasyonu

        m_kosucu.SetTime(kosucuTime);

        m_kosucuTravel = std::fmod(
            kosucuTime * Config::KosucuMoveSpeed,
            travelDistance
        );
    }
}



bool Intro::Draw(
    Gdiplus::Graphics& graphics,
    int width,
    int height) const
{
    if (!m_logo || width <= 0 || height <= 0)
        return false;

    const float windowWidth =
        static_cast<float>(width);

    const float windowHeight =
        static_cast<float>(height);

    const float imageWidth =
        static_cast<float>(m_logo->GetWidth());

    const float imageHeight =
        static_cast<float>(m_logo->GetHeight());

    // Logo icin ayrilan maksimum alan

    const float maxWidth =
        windowWidth * Config::LogoMaxWidth;

    const float maxHeight =
        windowHeight * Config::LogoMaxHeight;

    // En-boy oranini koruyan olceklendirme

    const float scaleX = maxWidth / imageWidth;
    const float scaleY = maxHeight / imageHeight;

    const float scale =
        (std::min)(scaleX, scaleY);

    const float drawWidth =
        imageWidth * scale;

    const float drawHeight =
        imageHeight * scale;

    // Logoyu ekranin ortasina yerlestir

    const float positionX =
        (windowWidth - drawWidth) / 2.0f;

    const float positionY =
        (windowHeight - drawHeight) / 2.0f;

    // PNG seffafligini koru

    graphics.SetCompositingMode(
        Gdiplus::CompositingModeSourceOver
    );

    // Yuksek kaliteli olceklendirme

    graphics.SetInterpolationMode(
        Gdiplus::InterpolationModeBilinear
    );

    const Gdiplus::RectF destination(
        positionX,
        positionY,
        drawWidth,
        drawHeight
    );


    // Once logoyu ciz

// Timeline izin veriyorsa logoyu ciz

    if (m_timelineState.logoVisible)
    {
        if (graphics.DrawImage(
            m_logo.get(),
            destination) != Gdiplus::Ok)
        {
            return false;
        }
    }

    // Kosucu zamani gelmediyse cizme

    if (!m_timelineState.kosucuVisible)
        return true;

    // Kosucunun konumunu belirle

    // Kosucunun konumunu belirle


// Kosucunun konumunu belirle

    constexpr double outsideMargin =
        static_cast<double>(
            Config::KosucuMaxWidth
            ) / 2.0 +
        Config::KosucuOutsideMargin;

    double normalizedPosition =
        -outsideMargin + m_kosucuTravel;

    // Hareket yonunu belirle

    if constexpr (!Config::KosucuMoveRight)
    {
        normalizedPosition =
            1.0 - normalizedPosition;
    }

    const float kosucuCenterX =
        windowWidth *
        static_cast<float>(normalizedPosition);

    const float kosucuBottomY =
        windowHeight * Config::KosucuBottom;


    const float kosucuMaxWidth =
        windowWidth * Config::KosucuMaxWidth;

    const float kosucuMaxHeight =
        windowHeight * Config::KosucuMaxHeight;

    // Kosucu animasyonunu ciz

    return m_kosucu.Draw(
        graphics,
        kosucuCenterX,
        kosucuBottomY,
        kosucuMaxWidth,
        kosucuMaxHeight
    );

}
