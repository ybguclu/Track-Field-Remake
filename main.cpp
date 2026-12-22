
#include <Windows.h>
#include "Window.hpp"

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE,
    PWSTR,
    int showCommand)
{
    Window window;

    if (!window.Initialize(instance, showCommand))
    {
        MessageBoxW(
            nullptr,
            L"Oyun penceresi olusturulamadi.",
            L"Baslatma Hatasi",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }

    return window.Run();
}
