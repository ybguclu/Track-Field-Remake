#include "Window.hpp"
#include "Config.hpp"

#include <chrono>
#include <cwchar>
#include <ratio>
#include "Window.hpp"
#include "Config.hpp"

bool Window::Initialize(
    HINSTANCE instance,
    int showCommand)
{
    if (!m_renderer.Initialize())
        return false;

    if (!m_intro.Initialize())
        return false;

    if (!m_d2dRenderer.Initialize())
        return false;

    WNDCLASSEXW windowClass{};

    windowClass.cbSize = sizeof(WNDCLASSEXW);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hIconSm = windowClass.hIcon;
    windowClass.hbrBackground =
        static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    windowClass.lpszClassName = Config::WindowClass;

    if (RegisterClassExW(&windowClass) == 0)
        return false;

    constexpr DWORD style = (WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME);

    RECT windowRect
    {
        0,
        0,
        Config::WindowWidth,
        Config::WindowHeight
    };

    if (!AdjustWindowRectEx(&windowRect, style, FALSE, 0))
        return false;

    const int width =
        windowRect.right - windowRect.left;

    const int height =
        windowRect.bottom - windowRect.top;

    RECT workArea{};

    int positionX = CW_USEDEFAULT;
    int positionY = CW_USEDEFAULT;

    if (SystemParametersInfoW(
        SPI_GETWORKAREA, 0, &workArea, 0))
    {
        positionX = workArea.left +
            (workArea.right - workArea.left - width) / 2;

        positionY = workArea.top +
            (workArea.bottom - workArea.top - height) / 2;
    }

    m_window = CreateWindowExW(
        0,
        Config::WindowClass,
        Config::WindowTitle,
        style,
        positionX,
        positionY,
        width,
        height,
        nullptr,
        nullptr,
        instance,
        this
    );

    if (m_window == nullptr)
        return false;

    ShowWindow(m_window, showCommand);
    UpdateWindow(m_window);

    return true;
}



int Window::Run()
{
    using Clock = std::chrono::steady_clock;

    using TimerTicks = std::chrono::duration<
        LONGLONG,
        std::ratio<1, 10000000>
    >;

    static_assert(Config::TargetFPS > 0);

    // Monitor yenileme hizini belirle

    const auto detectRefreshRate = [this]() -> int
        {
            if constexpr (!Config::AutoDetectRefreshRate)
            {
                return Config::TargetFPS;
            }

            HMONITOR monitor = MonitorFromWindow(
                m_window,
                MONITOR_DEFAULTTONEAREST
            );

            MONITORINFOEXW monitorInfo{};
            monitorInfo.cbSize = sizeof(monitorInfo);

            if (!GetMonitorInfoW(
                monitor,
                reinterpret_cast<MONITORINFO*>(
                    &monitorInfo)))
            {
                return Config::TargetFPS;
            }

            DEVMODEW displayMode{};
            displayMode.dmSize = sizeof(displayMode);

            if (EnumDisplaySettingsW(
                monitorInfo.szDevice,
                ENUM_CURRENT_SETTINGS,
                &displayMode))
            {
                if (displayMode.dmDisplayFrequency > 1 &&
                    displayMode.dmDisplayFrequency <= 1000)
                {
                    return static_cast<int>(
                        displayMode.dmDisplayFrequency
                        );
                }
            }

            return Config::TargetFPS;
        };

    int targetFPS = detectRefreshRate();

    // Hedef kare suresini hesapla

    const auto calculateFrameDuration =
        [](int fps)
        {
            return std::chrono::duration_cast<
                Clock::duration>(
                    std::chrono::duration<double>(
                        1.0 / static_cast<double>(fps)
                    )
                );
        };

    auto frameDuration =
        calculateFrameDuration(targetFPS);

    // Yuksek hassasiyetli zamanlayici

    struct FrameTimer
    {
        HANDLE handle = nullptr;

        ~FrameTimer()
        {
            if (handle != nullptr)
                CloseHandle(handle);
        }
    };

    FrameTimer timer;

    timer.handle = CreateWaitableTimerExW(
        nullptr,
        nullptr,
        CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
        TIMER_MODIFY_STATE | SYNCHRONIZE
    );

    // Yuksek hassasiyet desteklenmiyorsa
    // standart zamanlayici kullan

    if (timer.handle == nullptr)
    {
        timer.handle = CreateWaitableTimerExW(
            nullptr,
            nullptr,
            0,
            TIMER_MODIFY_STATE | SYNCHRONIZE
        );
    }
    // Intro muzigini baslat

    if (!m_intro.StartAudio())
    {
        MessageBoxW(
            m_window,
            L"Intro.mp3 oynatilamadi.",
            L"Ses Sistemi Hatasi",
            MB_OK | MB_ICONWARNING
        );
    }

    auto previousTime = Clock::now();
    auto nextFrame = previousTime;
    auto fpsTimer = previousTime;

    unsigned int frameCount = 0;

    double deltaTime = 0.0;
    double fps = 0.0;

    MSG message{};

    while (true)
    {
        // 1. Windows mesajlarini isle

        while (PeekMessageW(
            &message,
            nullptr,
            0,
            0,
            PM_REMOVE))
        {
            if (message.message == WM_QUIT)
            {
                return static_cast<int>(
                    message.wParam
                    );
            }

            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        // 2. Hassas kare bekleme

        const auto currentTime = Clock::now();

        if (currentTime < nextFrame)
        {
            const auto remaining =
                nextFrame - currentTime;

            bool timerStarted = false;

            if (timer.handle != nullptr)
            {
                const auto ticks =
                    std::chrono::ceil<TimerTicks>(
                        remaining
                    );

                LARGE_INTEGER dueTime{};
                dueTime.QuadPart = -ticks.count();

                timerStarted =
                    SetWaitableTimer(
                        timer.handle,
                        &dueTime,
                        0,
                        nullptr,
                        nullptr,
                        FALSE
                    ) != FALSE;
            }

            DWORD waitResult = 0;

            if (timerStarted)
            {
                waitResult =
                    MsgWaitForMultipleObjectsEx(
                        1,
                        &timer.handle,
                        INFINITE,
                        QS_ALLINPUT,
                        MWMO_INPUTAVAILABLE
                    );
            }
            else
            {
                // Guvenli yedek bekleme yontemi

                const auto milliseconds =
                    std::chrono::ceil<
                    std::chrono::milliseconds>(
                        remaining
                    );

                waitResult =
                    MsgWaitForMultipleObjectsEx(
                        0,
                        nullptr,
                        static_cast<DWORD>(
                            milliseconds.count()
                            ),
                        QS_ALLINPUT,
                        MWMO_INPUTAVAILABLE
                    );
            }

            if (waitResult == WAIT_FAILED)
                return -1;

            continue;
        }

        // 3. Delta Time hesapla

        deltaTime =
            std::chrono::duration<double>(
                currentTime - previousTime
            ).count();

        previousTime = currentTime;

        // 4. Intro sahnesini guncelle

// Intro muzik ve zaman cizelgesi guncelleme
        m_intro.Update(deltaTime);

        // Direct2D animasyon ve hareket senkronizasyonu
        m_d2dRenderer.Update(
            m_intro.GetTimelineSeconds(),
            m_intro.GetTimelineDuration()
        );

        // 5. Kareyi ekrana ciz

        InvalidateRect(
            m_window,
            nullptr,
            FALSE
        );

        UpdateWindow(m_window);

        // 6. FPS hesapla

        ++frameCount;

        const double elapsed =
            std::chrono::duration<double>(
                currentTime - fpsTimer
            ).count();

        if (elapsed >= 1.0)
        {
            fps = static_cast<double>(
                frameCount
                ) / elapsed;

            // Monitor degisikliklerini kontrol et

            const int newTargetFPS =
                detectRefreshRate();

            if (newTargetFPS != targetFPS)
            {
                targetFPS = newTargetFPS;

                frameDuration =
                    calculateFrameDuration(
                        targetFPS
                    );

                nextFrame = currentTime;
            }


            if constexpr (Config::ShowFPS)
            {
                double musicPosition = 0.0;
                double musicDuration = 0.0;

                wchar_t positionText[32] = L"--";
                wchar_t durationText[32] = L"--";

                if (m_intro.TryGetAudioPosition(
                    musicPosition))
                {
                    swprintf_s(
                        positionText,
                        32,
                        L"%.3f",
                        musicPosition
                    );
                }

                if (m_intro.TryGetAudioDuration(
                    musicDuration))
                {
                    swprintf_s(
                        durationText,
                        32,
                        L"%.3f",
                        musicDuration
                    );
                }

                wchar_t title[256]{};

                swprintf_s(
                    title,
                    256,
                    L"%ls | Hedef: %d | FPS: %.1f | Delta: %.2f ms | Muzik: %ls / %ls sn",
                    Config::WindowTitle,
                    targetFPS,
                    fps,
                    deltaTime * 1000.0,
                    positionText,
                    durationText
                );

                SetWindowTextW(m_window, title);
            }


            frameCount = 0;
            fpsTimer = currentTime;
        }

        // 7. Sabit zaman cizelgesini koru

        nextFrame += frameDuration;

        // Kacirilan zaman dilimlerini atla

        if (nextFrame <= currentTime)
        {
            const auto missedFrames =
                (currentTime - nextFrame) /
                frameDuration + 1;

            nextFrame +=
                frameDuration * missedFrames;
        }
    }
}



HWND Window::GetHandle() const noexcept
{
    return m_window;
}


LRESULT CALLBACK Window::WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    Window* window = reinterpret_cast<Window*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA)
        );

    switch (message)
    {
    case WM_NCCREATE:
    {
        const auto* createStruct =
            reinterpret_cast<const CREATESTRUCTW*>(
                lParam
                );

        window = static_cast<Window*>(
            createStruct->lpCreateParams
            );

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(window)
        );

        break;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
    {
        PAINTSTRUCT paint{};

        HDC deviceContext = BeginPaint(hwnd, &paint);

        RECT clientRect{};

        bool rendered = false;

        if (window != nullptr &&
            GetClientRect(hwnd, &clientRect))
        {
            const int width =
                clientRect.right - clientRect.left;

            const int height =
                clientRect.bottom - clientRect.top;

            rendered = window->m_d2dRenderer.Render(
                hwnd,
                width,
                height
            );
        }

        if (!rendered)
        {
            FillRect(
                deviceContext,
                &paint.rcPaint,
                static_cast<HBRUSH>(
                    GetStockObject(BLACK_BRUSH)
                    )
            );
        }

        EndPaint(hwnd, &paint);

        return 0;
    }

    case WM_KEYDOWN:
    {
        if (wParam == VK_ESCAPE)
        {
            DestroyWindow(hwnd);
            return 0;
        }

        break;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_NCDESTROY:
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        break;
    }

    return DefWindowProcW(
        hwnd,
        message,
        wParam,
        lParam
    );
}

