
#pragma once

#include <Windows.h>
#include <gdiplus.h>

class Intro;

class Renderer
{
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool Initialize();

    void Shutdown();

    bool Render(
        HDC deviceContext,
        int width,
        int height,
        const Intro& intro
    );

private:
    bool ResizeBackBuffer(
        HDC deviceContext,
        int width,
        int height
    );

    void ReleaseBackBuffer();

    ULONG_PTR m_gdiToken = 0;

    HDC m_backDC = nullptr;
    HBITMAP m_backBitmap = nullptr;
    HGDIOBJ m_previousBitmap = nullptr;

    int m_width = 0;
    int m_height = 0;
};
