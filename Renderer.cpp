#include "Renderer.hpp"
#include "Intro.hpp"

Renderer::~Renderer()
{
    Shutdown();
}

bool Renderer::Initialize()
{
    if (m_gdiToken != 0)
        return true;

    Gdiplus::GdiplusStartupInput startupInput;

    ULONG_PTR token = 0;

    const Gdiplus::Status status =
        Gdiplus::GdiplusStartup(
            &token,
            &startupInput,
            nullptr
        );

    if (status != Gdiplus::Ok)
        return false;

    m_gdiToken = token;

    return true;
}

void Renderer::Shutdown()
{
    ReleaseBackBuffer();

    if (m_gdiToken != 0)
    {
        Gdiplus::GdiplusShutdown(m_gdiToken);
        m_gdiToken = 0;
    }
}

void Renderer::ReleaseBackBuffer()
{
    if (m_backDC != nullptr &&
        m_previousBitmap != nullptr)
    {
        SelectObject(
            m_backDC,
            m_previousBitmap
        );
    }

    if (m_backBitmap != nullptr)
    {
        DeleteObject(m_backBitmap);
        m_backBitmap = nullptr;
    }

    if (m_backDC != nullptr)
    {
        DeleteDC(m_backDC);
        m_backDC = nullptr;
    }

    m_previousBitmap = nullptr;

    m_width = 0;
    m_height = 0;
}

bool Renderer::ResizeBackBuffer(
    HDC deviceContext,
    int width,
    int height)
{
    if (width <= 0 || height <= 0)
        return false;

    if (m_backDC != nullptr &&
        m_width == width &&
        m_height == height)
    {
        return true;
    }

    // Yeni bellek tamponu olustur

    HDC newDC = CreateCompatibleDC(
        deviceContext
    );

    if (newDC == nullptr)
        return false;

    HBITMAP newBitmap =
        CreateCompatibleBitmap(
            deviceContext,
            width,
            height
        );

    if (newBitmap == nullptr)
    {
        DeleteDC(newDC);
        return false;
    }

    HGDIOBJ previousBitmap =
        SelectObject(newDC, newBitmap);

    if (previousBitmap == nullptr ||
        previousBitmap == HGDI_ERROR)
    {
        DeleteObject(newBitmap);
        DeleteDC(newDC);

        return false;
    }

    // Eski tamponu guvenli sekilde temizle

    ReleaseBackBuffer();

    m_backDC = newDC;
    m_backBitmap = newBitmap;
    m_previousBitmap = previousBitmap;

    m_width = width;
    m_height = height;

    return true;
}




bool Renderer::Render(
    HDC deviceContext,
    int width,
    int height,
    const Intro& intro)
{
    if (m_gdiToken == 0)
        return false;

    if (!ResizeBackBuffer(
        deviceContext,
        width,
        height))
    {
        return false;
    }

    // 1. Bellek tamponuna cizim

    {
        Gdiplus::Graphics graphics(m_backDC);

        if (graphics.GetLastStatus() != Gdiplus::Ok)
            return false;

        graphics.SetSmoothingMode(
            Gdiplus::SmoothingModeAntiAlias
        );

        // Arka plani temizle

        graphics.Clear(
            Gdiplus::Color(255, 0, 0, 0)
        );

        // Intro sahnesini ciz

         if (!intro.Draw(graphics, width, height))
           return false;

        // Cizimlerin tamamlanmasini bekle

        graphics.Flush(
            Gdiplus::FlushIntentionSync
        );
    }

    // 2. Tamponu ekrana aktar

    const BOOL result = BitBlt(
        deviceContext,
        0,
        0,
        width,
        height,
        m_backDC,
        0,
        0,
        SRCCOPY
    );

    GdiFlush();

    return result != FALSE;
}

