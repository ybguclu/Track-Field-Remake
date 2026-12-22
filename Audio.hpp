
#pragma once

#include <Windows.h>
#include <mfplay.h>

enum class AudioPlaybackState
{
    Idle,
    Loading,
    Playing,
    Ended,
    Failed
};

class Audio
{
public:
    Audio() = default;
    ~Audio();

    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool Play(const wchar_t* filePath);

    void Shutdown();

    bool TryGetPositionSeconds(
        double& seconds
    ) const;

    bool TryGetDurationSeconds(
        double& seconds
    ) const;

    AudioPlaybackState GetPlaybackState() const noexcept;

private:
    IMFPMediaPlayer* m_player = nullptr;

    IMFPMediaPlayerCallback* m_callback = nullptr;

    bool m_comInitialized = false;
};
