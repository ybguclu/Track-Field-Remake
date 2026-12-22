
#pragma once

namespace Config
{
    inline constexpr wchar_t WindowTitle[] = L"Athletics";
    inline constexpr wchar_t WindowClass[] = L"AthleticsWindow";

    inline constexpr int WindowWidth = 1280;
    inline constexpr int WindowHeight = 720;

    // Logo ayarlari
    inline constexpr wchar_t LogoPath[] =
        L"Assets/Images/Logo.png";

    inline constexpr float LogoMaxWidth = 0.85f;
    inline constexpr float LogoMaxHeight = 0.40f;


    // Kosucu animasyon ayarlari

    inline constexpr int KosucuFrameCount = 8;

    inline constexpr const wchar_t*
        KosucuFiles[KosucuFrameCount] =
    {
        L"Assets/Sprites/Kosucu_01.png",
        L"Assets/Sprites/Kosucu_02.png",
        L"Assets/Sprites/Kosucu_03.png",
        L"Assets/Sprites/Kosucu_04.png",
        L"Assets/Sprites/Kosucu_05.png",
        L"Assets/Sprites/Kosucu_06.png",
        L"Assets/Sprites/Kosucu_07.png",
        L"Assets/Sprites/Kosucu_08.png"
    };

    inline constexpr double KosucuFrameRate = 12.0;

    inline constexpr float KosucuMaxWidth = 0.22f;
    inline constexpr float KosucuMaxHeight = 0.19f;
    inline constexpr float KosucuBottom = 0.92f;

    // Kosucu hareket ayarlari

    inline constexpr double KosucuMoveSpeed = 0.25;

    inline constexpr double KosucuOutsideMargin = 0.02;

    inline constexpr bool KosucuMoveRight = true;

    // Intro zaman cizelgesi

    inline constexpr double LogoStartSeconds = 0.0;

    inline constexpr double KosucuStartSeconds = 1.0;

    // Kosucu bitis ayarlari

    inline constexpr double KosucuStopX = 0.81;

    inline constexpr double KosucuStopBeforeEnd = 0.50;

    inline constexpr double IntroDurationFallback = 16.104;

    // Ses ayarlari

    inline constexpr wchar_t IntroMusicPath[] =
        L"Assets/Audio/Intro.mp3";


    // FPS ayarlari
    inline constexpr bool AutoDetectRefreshRate = true;
    inline constexpr int TargetFPS = 180;

    // Bilgilendirme
    inline constexpr bool ShowFPS = true;
}
