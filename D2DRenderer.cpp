#include "D2DRenderer.hpp"

#include <cmath>
#include <cwchar>
#include <algorithm>

#pragma comment(lib, "d2d1.lib")

namespace
{
    // Kosucu hemen harekete baslar
    constexpr double KosucuEntryDelay = 0.0;

    // Logo kosucudan 1 saniye sonra girer
    constexpr double LogoEntryDelay = 0.35;

    // Kosucu ekran gecisi sayisi
    constexpr int KosucuPassCount = 3;

    // Muzik bitmeden once cikis suresi
    constexpr double KosucuExitBeforeEnd = 2.0;

    // Sabit sanal oyun cozunurlugu
    constexpr float VirtualWidth = 1280.0f;
    constexpr float VirtualHeight = 720.0f;
}


// ============================================================
// DIRECT2D BASLATMA
// ============================================================

bool D2DRenderer::Initialize()
{
    // WIC sistemini baslat
    if (!m_wic.Initialize())
    {
        OutputDebugStringW(
            L"HATA: WIC Factory olusturulamadi.\n"
        );

        return false;
    }

    // Direct2D Factory olustur
    const HRESULT result = D2D1CreateFactory(
        D2D1_FACTORY_TYPE_SINGLE_THREADED,
        m_factory.GetAddressOf()
    );

    if (FAILED(result))
    {
        OutputDebugStringW(
            L"HATA: Direct2D Factory olusturulamadi.\n"
        );

        return false;
    }

    OutputDebugStringW(
        L"BASARILI: Direct2D Factory olusturuldu.\n"
    );

    return true;
}


// ============================================================
// RENDER TARGET OLUSTURMA
// ============================================================

bool D2DRenderer::CreateRenderTarget(
    HWND hwnd,
    int width,
    int height
)
{
    if (m_factory.Get() == nullptr)
    {
        return false;
    }

    if (width <= 0 || height <= 0)
    {
        return false;
    }

    // Donanim hizlandirmali Render Target ayarlari
    const D2D1_RENDER_TARGET_PROPERTIES properties =
        D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_HARDWARE,

            D2D1::PixelFormat(
                DXGI_FORMAT_UNKNOWN,
                D2D1_ALPHA_MODE_UNKNOWN
            ),

            96.0f,
            96.0f
        );

    // Pencereye ait Render Target ayarlari
    const D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProperties =
        D2D1::HwndRenderTargetProperties(
            hwnd,

            D2D1::SizeU(
                static_cast<UINT32>(width),
                static_cast<UINT32>(height)
            ),

            D2D1_PRESENT_OPTIONS_IMMEDIATELY
        );

    // Render Target olustur
    HRESULT result = m_factory->CreateHwndRenderTarget(
        properties,
        hwndProperties,
        m_renderTarget.GetAddressOf()
    );

    if (FAILED(result))
    {
        if (!m_errorReported)
        {
            OutputDebugStringW(
                L"HATA: Direct2D Render Target olusturulamadi.\n"
            );

            m_errorReported = true;
        }

        return false;
    }

    // Logo ve kosucu bitmap kaynaklarini olustur
    if (!LoadSceneBitmaps())
    {
        m_assetLoadFailed = true;

        ReleaseRenderTarget();

        return false;
    }

    m_errorReported = false;

    OutputDebugStringW(
        L"BASARILI: Direct2D donanim hizlandirma aktif.\n"
    );

    return true;
}


// ============================================================
// BITMAP KAYNAKLARINI YUKLEME
// ============================================================

bool D2DRenderer::LoadSceneBitmaps()
{
    if (m_renderTarget.Get() == nullptr)
    {
        return false;
    }

    // Maksimum animasyon karesi genisligini sifirla
    m_kosucuMaxFrameWidth = 0;

    // Logo bitmap kaynagini yukle
    HRESULT result = m_wic.LoadBitmap(
        m_renderTarget.Get(),
        Config::LogoPath,
        m_logoBitmap.GetAddressOf()
    );

    if (FAILED(result))
    {
        OutputDebugStringW(
            L"HATA: Logo.png yuklenemedi.\n"
        );

        return false;
    }

    // Sekiz kosucu animasyon karesini yukle
    for (std::size_t i = 0;
        i < m_kosucuBitmaps.size();
        ++i)
    {
        result = m_wic.LoadBitmap(
            m_renderTarget.Get(),
            Config::KosucuFiles[i],
            m_kosucuBitmaps[i].GetAddressOf()
        );

        if (FAILED(result))
        {
            OutputDebugStringW(
                L"HATA: Kosucu bitmap yuklenemedi: "
            );

            OutputDebugStringW(
                Config::KosucuFiles[i]
            );

            OutputDebugStringW(L"\n");

            return false;
        }

        // Animasyon karesinin piksel boyutunu al
        const D2D1_SIZE_U frameSize =
            m_kosucuBitmaps[i]->GetPixelSize();

        // En genis animasyon karesini belirle
        m_kosucuMaxFrameWidth = (std::max)(
            m_kosucuMaxFrameWidth,
            frameSize.width
            );
    }

    OutputDebugStringW(
        L"BASARILI: Direct2D bitmap kaynaklari 9/9 yuklendi.\n"
    );

    OutputDebugStringW(
        L"BASARILI: Kosucu hareket sinirlari hesaplandi.\n"
    );

    return true;
}


// ============================================================
// RENDER TARGET VE KAYNAKLARI SERBEST BIRAKMA
// ============================================================

void D2DRenderer::ReleaseRenderTarget()
{
    // Logo bitmap kaynagini serbest birak
    m_logoBitmap.Reset();

    // Kosucu bitmap kaynaklarini serbest birak
    for (auto& bitmap : m_kosucuBitmaps)
    {
        bitmap.Reset();
    }

    // Render Target kaynagini serbest birak
    m_renderTarget.Reset();
}


// ============================================================
// TIMELINE VE ANIMASYON GUNCELLEME
// ============================================================

void D2DRenderer::Update(
    double timelineSeconds,
    double musicDuration
)
{
    // Gecersiz zaman degerlerini kontrol et
    if (!std::isfinite(timelineSeconds) ||
        timelineSeconds < 0.0)
    {
        timelineSeconds = 0.0;
    }

    // Muzik suresi okunamazsa varsayilan sureyi kullan
    if (!std::isfinite(musicDuration) ||
        musicDuration <= 0.0)
    {
        musicDuration =
            Config::IntroDurationFallback;
    }


    // ========================================================
    // KOSUCU DURMA ZAMANI
    // ========================================================

    m_kosucuStopTime = (std::max)(
        0.0,
        musicDuration -
        KosucuExitBeforeEnd
        );


    // ========================================================
    // KOSUCU HAREKET ZAMANI
    // ========================================================

    // Muzik bitmeden once hareket zamanini sabitle
    m_kosucuElapsed = (std::min)(
        timelineSeconds,
        m_kosucuStopTime
        );


    // ========================================================
    // KOSUCU ANIMASYON ZAMANI
    // ========================================================

    // Animasyon kare sayisi
    const std::size_t frameCount =
        m_kosucuBitmaps.size();

    if (frameCount == 0)
    {
        return;
    }

    // Bir animasyon karesinin suresi
    const double frameDuration =
        1.0 / KosucuAnimationFPS;

    // Tam animasyon dongusunun suresi
    const double cycleDuration =
        frameDuration *
        static_cast<double>(frameCount);

    // Animasyonu muzik zamanina bagla
    m_kosucuAnimationTime = std::fmod(
        m_kosucuElapsed,
        cycleDuration
    );

    // Gosterilecek animasyon karesini belirle
    m_kosucuFrame = static_cast<std::size_t>(
        m_kosucuAnimationTime / frameDuration
        ) % frameCount;
}


// ============================================================
// ANA CIZIM FONKSIYONU
// ============================================================

bool D2DRenderer::Render(
    HWND hwnd,
    int width,
    int height
)
{
    // Asset yukleme basarisizsa cizim yapma
    if (m_assetLoadFailed)
    {
        return false;
    }

    // Gecersiz pencere boyutlarini engelle
    if (width <= 0 || height <= 0)
    {
        return false;
    }

    // Render Target yoksa olustur
    if (m_renderTarget.Get() == nullptr)
    {
        if (!CreateRenderTarget(hwnd, width, height))
        {
            return false;
        }
    }

    // Mevcut Render Target boyutlari
    const D2D1_SIZE_U currentSize =
        m_renderTarget->GetPixelSize();

    // Yeni pencere boyutlari
    const UINT32 newWidth =
        static_cast<UINT32>(width);

    const UINT32 newHeight =
        static_cast<UINT32>(height);

    // Pencere boyutu degismisse Render Target'i guncelle
    if (currentSize.width != newWidth ||
        currentSize.height != newHeight)
    {
        const HRESULT resizeResult =
            m_renderTarget->Resize(
                D2D1::SizeU(
                    newWidth,
                    newHeight
                )
            );

        if (FAILED(resizeResult))
        {
            ReleaseRenderTarget();

            return false;
        }
    }

    // Pencere boyutlarini float olarak hesapla
// Gercek pencere boyutlari
    const float actualWidth =
        static_cast<float>(width);

    const float actualHeight =
        static_cast<float>(height);

    // Sabit oyun koordinatlari
    const float windowWidth = VirtualWidth;
    const float windowHeight = VirtualHeight;

    // En-boy oranini koruyan olceklendirme
    const float viewportScale = (std::min)(
        actualWidth / VirtualWidth,
        actualHeight / VirtualHeight
        );

    // Olceklendirilmis ekran boyutlari
    const float viewportWidth =
        VirtualWidth * viewportScale;

    const float viewportHeight =
        VirtualHeight * viewportScale;

    // Sanal ekrani pencerenin ortasina yerlestir
    const float viewportX =
        (actualWidth - viewportWidth) * 0.5f;

    const float viewportY =
        (actualHeight - viewportHeight) * 0.5f;

    // ========================================================
// ORTAK LOGO VE KOSUCU HAREKET HIZI
// ========================================================

// Varsayilan ortak hareket hizi
    double sceneSpeed = (std::max)(
        0.001,
        Config::KosucuMoveSpeed
        );

    // Kosucu referans bitmap kaynagi
    if (!m_kosucuBitmaps.empty() &&
        m_kosucuBitmaps[0].Get() != nullptr)
    {
        const D2D1_SIZE_U referenceSize =
            m_kosucuBitmaps[0]->GetPixelSize();

        if (referenceSize.height > 0)
        {
            // Kosucu olceklendirme orani
            const float runnerScale =
                (windowHeight * 0.18f) /
                static_cast<float>(
                    referenceSize.height
                    );

            // En genis kosucu karesinin normalize genisligi
            const double normalizedWidth =
                (
                    static_cast<double>(
                        m_kosucuMaxFrameWidth
                        ) *
                    static_cast<double>(runnerScale)
                    ) /
                static_cast<double>(windowWidth);

            // Bir tam ekran gecisinin mesafesi
            const double passDistance =
                1.0 +
                normalizedWidth +
                Config::KosucuOutsideMargin * 2.0;

            // Toplam gecis mesafesi
            const double totalDistance =
                passDistance *
                static_cast<double>(KosucuPassCount);

            // Kullanilabilir hareket suresi
            const double availableTime = (std::max)(
                0.001,
                m_kosucuStopTime -
                KosucuEntryDelay
                );

            // Gecisleri tamamlamak icin gerekli hiz
            const double requiredSpeed =
                totalDistance / availableTime;

            // Logo ve kosucu icin tek ortak hiz
            sceneSpeed = (std::max)(
                sceneSpeed,
                requiredSpeed
                );
        }
    }


    // ========================================================
    // CIZIMI BASLAT
    // ========================================================

    m_renderTarget->BeginDraw();

    // Arka plani siyaha boya
    m_renderTarget->Clear(
        D2D1::ColorF(
            D2D1::ColorF::Black
        )
    );

    // Sanal cozunurlugu gercek pencereye olceklendir
    m_renderTarget->SetTransform(
        D2D1::Matrix3x2F::Scale(
            viewportScale,
            viewportScale
        ) *
        D2D1::Matrix3x2F::Translation(
            viewportX,
            viewportY
        )
    );

    // Oyun alaninin disina cizimi engelle
    m_renderTarget->PushAxisAlignedClip(
        D2D1::RectF(
            0.0f,
            0.0f,
            VirtualWidth,
            VirtualHeight
        ),

        D2D1_ANTIALIAS_MODE_ALIASED
    );


    // ========================================================
    // LOGO CIZIMI
    // ========================================================

    if (m_logoBitmap.Get() != nullptr)
    {
        // Logonun orijinal boyutlari
        const D2D1_SIZE_U imageSize =
            m_logoBitmap->GetPixelSize();

        const float imageWidth =
            static_cast<float>(imageSize.width);

        const float imageHeight =
            static_cast<float>(imageSize.height);

        if (imageWidth > 0.0f &&
            imageHeight > 0.0f)
        {
            // Logonun maksimum boyutlari
            const float maxWidth =
                windowWidth * Config::LogoMaxWidth;

            const float maxHeight =
                windowHeight * Config::LogoMaxHeight;

            // En-boy oranini koruyan olcek
            const float scale = (std::min)(
                maxWidth / imageWidth,
                maxHeight / imageHeight
                );

            // Cizim boyutlari
            const float drawWidth =
                imageWidth * scale;

            const float drawHeight =
                imageHeight * scale;


            // Logo ekranin tamamen solunda baslar
            const float startX = -drawWidth;

            // Logonun duracagi merkez konumu
            const float endX =
                (windowWidth - drawWidth) * 0.5f;

            // Kosucunun ekran disi boslugunu gecme suresi
            const double runnerMarginTime =
                Config::KosucuOutsideMargin /
                sceneSpeed;

            // Logo kosucu girdikten 1 saniye sonra baslar
            const double logoStartTime =
                KosucuEntryDelay +
                runnerMarginTime +
                LogoEntryDelay;

            // Logonun hareket suresi
            const double logoElapsed = (std::max)(
                0.0,
                m_kosucuElapsed - logoStartTime
                );

            // Logonun kat ettigi mesafe
            const float logoTravel =
                static_cast<float>(
                    logoElapsed *
                    sceneSpeed *
                    windowWidth
                    );

            // Logo merkeze ulastiginda durur
            const float positionX = (std::min)(
                startX + logoTravel,
                endX
                );

            const float positionY =
                windowHeight * 0.26f -
                drawHeight * 0.5f;

            // Hedef cizim alani
            const D2D1_RECT_F destination =
                D2D1::RectF(
                    positionX,
                    positionY,
                    positionX + drawWidth,
                    positionY + drawHeight
                );

            // GPU hizlandirmali logo cizimi
            m_renderTarget->DrawBitmap(
                m_logoBitmap.Get(),
                &destination,
                1.0f,
                D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                nullptr
            );
        }
    }


    // ========================================================
    // KOSUCU ANIMASYONU CIZIMI
    // ========================================================

    if (m_kosucuFrame < m_kosucuBitmaps.size() &&
        m_kosucuElapsed >= KosucuEntryDelay &&
        m_kosucuElapsed < m_kosucuStopTime)
    {
        // Mevcut animasyon karesini al
        ID2D1Bitmap* kosucuBitmap =
            m_kosucuBitmaps[m_kosucuFrame].Get();

        if (kosucuBitmap != nullptr)
        {
            // Mevcut animasyon karesinin boyutlari
            const D2D1_SIZE_U imageSize =
                kosucuBitmap->GetPixelSize();

            const float imageWidth =
                static_cast<float>(imageSize.width);

            const float imageHeight =
                static_cast<float>(imageSize.height);

            // Ilk kareyi referans olarak kullan
            ID2D1Bitmap* referenceBitmap =
                m_kosucuBitmaps[0].Get();

            if (referenceBitmap != nullptr &&
                imageWidth > 0.0f &&
                imageHeight > 0.0f)
            {
                const D2D1_SIZE_U referenceSize =
                    referenceBitmap->GetPixelSize();

                const float referenceHeight =
                    static_cast<float>(
                        referenceSize.height
                        );

                if (referenceHeight > 0.0f)
                {
                    // Kosucunun hedef yuksekligi
                    const float targetHeight =
                        windowHeight * 0.18f;

                    // Tum kareler icin ortak olcek
                    const float scale =
                        targetHeight / referenceHeight;

                    // Kosucunun cizim boyutlari
                    const float drawWidth =
                        imageWidth * scale;

                    const float drawHeight =
                        imageHeight * scale;


                    // ========================================
                    // KOSUCU HAREKET SINIRLARI
                    // ========================================

                    // En genis animasyon karesinin
                    // cizim genisligi
                    const double maxDrawWidth =
                        static_cast<double>(
                            m_kosucuMaxFrameWidth
                            ) *
                        static_cast<double>(scale);

                    // Normalize edilmis ekran disi mesafe
                    const double outsideMargin =
                        Config::KosucuOutsideMargin;

                    // Kosucunun yari genisligi
                    const double halfWidth =
                        (maxDrawWidth * 0.5) /
                        static_cast<double>(windowWidth);

                    // Sol ekran disi siniri
                    const double leftBoundary =
                        -halfWidth - outsideMargin;

                    // Sag ekran disi siniri
                    const double rightBoundary =
                        1.0 +
                        halfWidth +
                        outsideMargin;

                    // Bir tam ekran gecisinin mesafesi
                    const double cycleDistance =
                        rightBoundary - leftBoundary;


                    // ========================================
                    // KOSUCU GECIS SISTEMI
                    // ========================================

                    // Kosucunun hareket suresi
                    const double runnerElapsed = (std::max)(
                        0.0,
                        m_kosucuElapsed - KosucuEntryDelay
                        );

                    // Tamamlanacak toplam gecis mesafesi
                    const double totalDistance =
                        cycleDistance *
                        static_cast<double>(KosucuPassCount);

                    // Logo ile tamamen ayni yatay hareket hizi
                    const double travelledDistance =
                        runnerElapsed * sceneSpeed;

                    // Gecisler tamamlaninca kosucuyu cizme
                    if (travelledDistance < totalDistance)
                    {
                        // Mevcut gecisteki merkez konumu
                        double normalizedCenterX =
                            leftBoundary +
                            std::fmod(
                                travelledDistance,
                                cycleDistance
                            );

                        // Hareket yonunu uygula
                        if (!Config::KosucuMoveRight)
                        {
                            normalizedCenterX =
                                1.0 - normalizedCenterX;
                        }

                        // Normalize konumu piksele donustur
                        const float kosucuCenterX =
                            static_cast<float>(
                                normalizedCenterX * windowWidth
                                );

                        // Kosucunun yatay konumu
                        const float positionX =
                            kosucuCenterX - drawWidth * 0.9f;

                        // Kosucunun ayak hizasi
                        const float groundY =
                            windowHeight * 0.56f;

                        // Kosucunun dikey konumu
                        const float positionY =
                            groundY - drawHeight;

                        // Hedef cizim alani
                        const D2D1_RECT_F destination =
                            D2D1::RectF(
                                positionX,
                                positionY,
                                positionX + drawWidth,
                                positionY + drawHeight
                            );

                        // Mevcut animasyon karesini ciz
                        m_renderTarget->DrawBitmap(
                            kosucuBitmap,
                            &destination,
                            1.0f,
                            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                            nullptr
                        );
                    }
                }
            }
        }
    }


    // ========================================================
    // CIZIMI TAMAMLA VE KAREYI SUN
    // ========================================================

    // Sanal ekran kirpma alanini kaldir
    m_renderTarget->PopAxisAlignedClip();

    // Cizim donusumunu sifirla
    m_renderTarget->SetTransform(
        D2D1::Matrix3x2F::Identity()
    );

    const HRESULT result =
        m_renderTarget->EndDraw();

    // Render Target yeniden olusturulmaliysa
    if (result == D2DERR_RECREATE_TARGET)
    {
        ReleaseRenderTarget();

        return false;
    }

    // Diger cizim hatalarini kontrol et
    if (FAILED(result))
    {
        OutputDebugStringW(
            L"HATA: Direct2D kare sunumu basarisiz.\n"
        );

        ReleaseRenderTarget();

        return false;
    }

    return true;
}
