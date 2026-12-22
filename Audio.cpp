
#include "Audio.hpp"

#include <objbase.h>
#include <propidl.h>
#include <filesystem>
#include <cwchar>
#include <new>
#include <atomic>

namespace
{

    bool ReadTimeSeconds(
        HRESULT result,
        PROPVARIANT& value,
        double& seconds)
    {
        seconds = 0.0;

        bool success = false;

        constexpr double unitsPerSecond =
            10000000.0;

        if (SUCCEEDED(result))
        {
            if (value.vt == VT_I8 &&
                value.hVal.QuadPart >= 0)
            {
                seconds =
                    static_cast<double>(
                        value.hVal.QuadPart
                        ) / unitsPerSecond;

                success = true;
            }
            else if (value.vt == VT_UI8)
            {
                seconds =
                    static_cast<double>(
                        value.uhVal.QuadPart
                        ) / unitsPerSecond;

                success = true;
            }
        }

        PropVariantClear(&value);

        return success;
    }

    void LogAudioError(HRESULT result)
    {
        wchar_t message[128]{};

        swprintf_s(
            message,
            128,
            L"HATA: Ses sistemi HRESULT: 0x%08lX\n",
            static_cast<unsigned long>(result)
        );

        OutputDebugStringW(message);
    }

    // Media Foundation olay yoneticisi


    class AudioEvents final :
        public IMFPMediaPlayerCallback
    {
    public:
        HRESULT STDMETHODCALLTYPE QueryInterface(
            REFIID riid,
            void** object) override
        {
            if (object == nullptr)
                return E_POINTER;

            *object = nullptr;

            if (IsEqualIID(riid, __uuidof(IUnknown)) ||
                IsEqualIID(
                    riid,
                    __uuidof(IMFPMediaPlayerCallback)))
            {
                *object =
                    static_cast<IMFPMediaPlayerCallback*>(
                        this
                        );

                AddRef();

                return S_OK;
            }

            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override
        {
            return static_cast<ULONG>(
                InterlockedIncrement(&m_refCount)
                );
        }

        ULONG STDMETHODCALLTYPE Release() override
        {
            const ULONG count =
                static_cast<ULONG>(
                    InterlockedDecrement(&m_refCount)
                    );

            if (count == 0)
                delete this;

            return count;
        }

        void STDMETHODCALLTYPE OnMediaPlayerEvent(
            MFP_EVENT_HEADER* eventHeader) override
        {
            if (eventHeader == nullptr)
                return;

            if (FAILED(eventHeader->hrEvent))
            {
                m_state.store(
                    AudioPlaybackState::Failed
                );

                LogAudioError(eventHeader->hrEvent);

                return;
            }

            switch (eventHeader->eEventType)
            {
            case MFP_EVENT_TYPE_PLAY:

                m_state.store(
                    AudioPlaybackState::Playing
                );

                OutputDebugStringW(
                    L"BASARILI: Intro muzigi basladi.\n"
                );

                break;

            case MFP_EVENT_TYPE_PLAYBACK_ENDED:

                m_state.store(
                    AudioPlaybackState::Ended
                );

                OutputDebugStringW(
                    L"BILGI: Intro muzigi tamamlandi.\n"
                );

                break;

            default:
                break;
            }
        }

        AudioPlaybackState GetState() const noexcept
        {
            return m_state.load();
        }

    private:
        volatile LONG m_refCount = 1;

        std::atomic<AudioPlaybackState> m_state{
            AudioPlaybackState::Loading
        };

        ~AudioEvents() = default;
    };

}

Audio::~Audio()
{
    Shutdown();
}

bool Audio::Play(const wchar_t* filePath)
{
    Shutdown();

    // 1. Dosya yolunu kontrol et

    if (filePath == nullptr || filePath[0] == L'\0')
        return false;

    std::error_code error;

    const std::filesystem::path fullPath =
        std::filesystem::absolute(
            std::filesystem::path(filePath),
            error
        );

    if (error ||
        !std::filesystem::is_regular_file(
            fullPath,
            error
        ))
    {
        OutputDebugStringW(
            L"HATA: Intro.mp3 dosyasi bulunamadi.\n"
        );

        return false;
    }

    // 2. COM sistemini baslat

    const HRESULT comResult =
        CoInitializeEx(
            nullptr,
            COINIT_APARTMENTTHREADED
        );

    if (FAILED(comResult))
    {
        LogAudioError(comResult);
        return false;
    }

    m_comInitialized = true;

    // 3. Ses olay yoneticisini olustur

    m_callback = new (std::nothrow) AudioEvents();

    if (m_callback == nullptr)
    {
        LogAudioError(E_OUTOFMEMORY);

        Shutdown();

        return false;
    }

    // 4. Media Foundation oynaticisini olustur

    const HRESULT result =
        MFPCreateMediaPlayer(
            fullPath.c_str(),
            TRUE,
            0,
            m_callback,
            nullptr,
            &m_player
        );

    if (FAILED(result) || m_player == nullptr)
    {
        LogAudioError(
            FAILED(result) ? result : E_FAIL
        );

        Shutdown();

        return false;
    }

    OutputDebugStringW(
        L"BILGI: Intro.mp3 oynatma istegi gonderildi.\n"
    );

    return true;
}

void Audio::Shutdown()
{
    // Ses oynaticisini kapat

    if (m_player != nullptr)
    {
        m_player->Shutdown();
        m_player->Release();

        m_player = nullptr;
    }

    // Olay yoneticisini temizle

    if (m_callback != nullptr)
    {
        m_callback->Release();

        m_callback = nullptr;
    }

    // COM kaynaklarini serbest birak

    if (m_comInitialized)
    {
        CoUninitialize();

        m_comInitialized = false;
    }
}

bool Audio::TryGetPositionSeconds(
    double& seconds) const
{
    seconds = 0.0;

    if (m_player == nullptr)
        return false;

    PROPVARIANT value{};

    const HRESULT result =
        m_player->GetPosition(
            MFP_POSITIONTYPE_100NS,
            &value
        );

    return ReadTimeSeconds(
        result,
        value,
        seconds
    );
}

bool Audio::TryGetDurationSeconds(
    double& seconds) const
{
    seconds = 0.0;

    if (m_player == nullptr)
        return false;

    PROPVARIANT value{};

    const HRESULT result =
        m_player->GetDuration(
            MFP_POSITIONTYPE_100NS,
            &value
        );

    return ReadTimeSeconds(
        result,
        value,
        seconds
    );
}
AudioPlaybackState Audio::GetPlaybackState() const noexcept
{
    if (m_callback == nullptr)
        return AudioPlaybackState::Idle;

    const auto* events =
        static_cast<const AudioEvents*>(m_callback);

    return events->GetState();
}