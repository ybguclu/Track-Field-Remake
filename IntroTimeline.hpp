
#pragma once

#include "Config.hpp"

namespace IntroTimeline
{
    struct State
    {
        bool logoVisible = true;
        bool kosucuVisible = false;

        double kosucuSeconds = 0.0;
    };

    inline State Evaluate(
        double musicSeconds,
        bool playbackEnded) noexcept
    {
        State state{};

        state.logoVisible =
            musicSeconds >= Config::LogoStartSeconds;

        // Muzik bitse bile kosucuyu gizleme

        state.kosucuVisible =
            musicSeconds >= Config::KosucuStartSeconds ||
            playbackEnded;

        if (state.kosucuVisible)
        {
            state.kosucuSeconds =
                musicSeconds > Config::KosucuStartSeconds
                ? musicSeconds - Config::KosucuStartSeconds
                : 0.0;
        }

        return state;
    }
}
