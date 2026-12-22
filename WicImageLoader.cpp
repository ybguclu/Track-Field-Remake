
#include "WicImageLoader.hpp"

#include <objbase.h>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

WicImageLoader::~WicImageLoader()
{
    Shutdown();
}

bool WicImageLoader::Initialize()
{
    if (m_factory.Get() != nullptr)
        return true;

    // COM sistemini baslat

    const HRESULT comResult =
        CoInitializeEx(
            nullptr,
            COINIT_APARTMENTTHREADED
        );

    if (FAILED(comResult))
    {
        OutputDebugStringW(
            L"HATA: WIC COM baslatilamadi.\n"
        );

        return false;
    }

    m_comInitialized = true;

    // WIC Imaging Factory olustur

    const HRESULT result =
        CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(m_factory.GetAddressOf())
        );

    if (FAILED(result))
    {
        OutputDebugStringW(
            L"HATA: WIC Factory olusturulamadi.\n"
        );

        Shutdown();

        return false;
    }

    OutputDebugStringW(
        L"BASARILI: WIC Factory olusturuldu.\n"
    );

    return true;
}

HRESULT WicImageLoader::LoadBitmap(
    ID2D1RenderTarget* renderTarget,
    const wchar_t* filePath,
    ID2D1Bitmap** bitmap)
{
    if (renderTarget == nullptr ||
        filePath == nullptr ||
        bitmap == nullptr)
    {
        return E_POINTER;
    }

    *bitmap = nullptr;

    if (m_factory.Get() == nullptr)
        return E_UNEXPECTED;

    using Microsoft::WRL::ComPtr;

    ComPtr<IWICBitmapDecoder> decoder;

    ComPtr<IWICBitmapFrameDecode> frame;

    ComPtr<IWICFormatConverter> converter;

    // 1. PNG dosyasini ac

    HRESULT result =
        m_factory->CreateDecoderFromFilename(
            filePath,
            nullptr,
            GENERIC_READ,
            WICDecodeMetadataCacheOnLoad,
            decoder.GetAddressOf()
        );

    if (FAILED(result))
        return result;

    // 2. Gorsel karesini oku

    result = decoder->GetFrame(
        0,
        frame.GetAddressOf()
    );

    if (FAILED(result))
        return result;

    // 3. Piksel donusturucusunu olustur

    result = m_factory->CreateFormatConverter(
        converter.GetAddressOf()
    );

    if (FAILED(result))
        return result;

    // 4. PNG verisini 32-bit PBGRA bicimine cevir

    result = converter->Initialize(
        frame.Get(),
        GUID_WICPixelFormat32bppPBGRA,
        WICBitmapDitherTypeNone,
        nullptr,
        0.0,
        WICBitmapPaletteTypeCustom
    );

    if (FAILED(result))
        return result;

    // 5. Direct2D bitmap ozellikleri

    const D2D1_BITMAP_PROPERTIES properties =
        D2D1::BitmapProperties(
            D2D1::PixelFormat(
                DXGI_FORMAT_B8G8R8A8_UNORM,
                D2D1_ALPHA_MODE_PREMULTIPLIED
            ),
            96.0f,
            96.0f
        );

    // 6. Direct2D bitmap kaynagini olustur

    return renderTarget->CreateBitmapFromWicBitmap(
        converter.Get(),
        &properties,
        bitmap
    );
}

void WicImageLoader::Shutdown()
{
    m_factory.Reset();

    if (m_comInitialized)
    {
        CoUninitialize();

        m_comInitialized = false;
    }
}
