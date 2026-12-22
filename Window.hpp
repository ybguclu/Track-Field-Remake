
#pragma once

#include <Windows.h>

#include "Renderer.hpp"
#include "Intro.hpp"
#include "D2DRenderer.hpp"

class Window
{
public:
    bool Initialize(HINSTANCE instance, int showCommand);

    int Run();

    HWND GetHandle() const noexcept;

private:
    HWND m_window = nullptr;

    Renderer m_renderer;

    Intro m_intro;

    D2DRenderer m_d2dRenderer;

    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );
};
