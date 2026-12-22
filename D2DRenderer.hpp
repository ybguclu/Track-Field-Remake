
#pragma once

#include <Windows.h>
#include <d2d1.h>
#include <wrl/client.h>

#include <array>
#include <cstddef>

#include "Config.hpp"
#include "WicImageLoader.hpp"


class D2DRenderer
{
public:

    // ========================================================
    // KURUCU VE YIKICI
    // ========================================================

    D2DRenderer() = default;
    ~D2DRenderer() = default;

    // Kopyalamayi engelle
    D2DRenderer(const D2DRenderer&) = delete;

    D2DRenderer& operator=(
        const D2DRenderer&
        ) = delete;


    // ========================================================
    // DIRECT2D BASLATMA
    // ========================================================

    bool Initialize();


    // ========================================================
    // TIMELINE VE ANIMASYON GUNCELLEME
    // ========================================================

    void Update(
        double timelineSeconds,
        double musicDuration
    );


    // ========================================================
    // ANA CIZIM FONKSIYONU
    // ========================================================

    bool Render(
        HWND hwnd,
        int width,
        int height
    );


private:

    // ========================================================
    // RENDER TARGET YONETIMI
    // ========================================================

    bool CreateRenderTarget(
        HWND hwnd,
        int width,
        int height
    );

    void ReleaseRenderTarget();

    bool LoadSceneBitmaps();


    // ========================================================
    // WIC GORSEL YUKLEME SISTEMI
    // ========================================================

    WicImageLoader m_wic;


    // ========================================================
    // DIRECT2D KAYNAKLARI
    // ========================================================

    Microsoft::WRL::ComPtr<
        ID2D1Factory
    > m_factory;

    Microsoft::WRL::ComPtr<
        ID2D1HwndRenderTarget
    > m_renderTarget;


    // ========================================================
    // LOGO BITMAP KAYNAGI
    // ========================================================

    Microsoft::WRL::ComPtr<
        ID2D1Bitmap
    > m_logoBitmap;


    // ========================================================
    // KOSUCU BITMAP KAYNAKLARI
    // ========================================================

    std::array<
        Microsoft::WRL::ComPtr<ID2D1Bitmap>,
        Config::KosucuFrameCount
    > m_kosucuBitmaps;


    // ========================================================
    // KOSUCU ANIMASYON AYARLARI
    // ========================================================

    static constexpr double
        KosucuAnimationFPS = 12.0;


    // ========================================================
    // KOSUCU ANIMASYON DURUMU
    // ========================================================

    double m_kosucuAnimationTime = 0.0;

    std::size_t m_kosucuFrame = 0;


    // ========================================================
    // KOSUCU TIMELINE DURUMU
    // ========================================================

    // Kosucunun gecen hareket suresi
    double m_kosucuElapsed = 0.0;

    // Kosucunun duracagi muzik zamani
    double m_kosucuStopTime =
        Config::IntroDurationFallback -
        Config::KosucuStopBeforeEnd;


    // ========================================================
    // KOSUCU HAREKET SINIRLARI
    // ========================================================

    // En genis animasyon karesinin piksel boyutu
    UINT32 m_kosucuMaxFrameWidth = 0;


    // ========================================================
    // HATA YONETIMI
    // ========================================================

    bool m_errorReported = false;

    bool m_assetLoadFailed = false;
};
