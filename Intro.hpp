
#pragma once

#include <Windows.h>
#include <gdiplus.h>
#include <memory>

#include "Animation.hpp"
#include "Audio.hpp"
#include "IntroTimeline.hpp"

class Intro
{
public:
    bool Initialize();

    bool StartAudio();

    bool TryGetAudioPosition(
        double& seconds
    ) const;

    bool TryGetAudioDuration(
        double& seconds
    ) const;

    void Update(double deltaTime);

    // Intro zaman cizelgesinin mevcut konumu
    double GetTimelineSeconds() const
    {
        return m_timelineSeconds;
    }

    // Intro muzik suresi
    double GetTimelineDuration() const
    {
        return m_musicDuration;
    }

    bool Draw(
        Gdiplus::Graphics& graphics,
        int width,
        int height
    ) const;

private:
    std::unique_ptr<Gdiplus::Bitmap> m_logo;

    Animation m_kosucu;

    Audio m_audio;

    double m_kosucuTravel = 0.0;

    double m_timelineSeconds = 0.0;

    double m_musicDuration = 0.0;

    IntroTimeline::State m_timelineState{};
};
