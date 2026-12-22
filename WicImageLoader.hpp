
#pragma once

#include <Windows.h>
#include <d2d1.h>
#include <wincodec.h>
#include <wrl/client.h>

class WicImageLoader
{
public:
    WicImageLoader() = default;
    ~WicImageLoader();

    WicImageLoader(const WicImageLoader&) = delete;

    WicImageLoader& operator=(
        const WicImageLoader&) = delete;

    bool Initialize();

    HRESULT LoadBitmap(
        ID2D1RenderTarget* renderTarget,
        const wchar_t* filePath,
        ID2D1Bitmap** bitmap
    );

private:
    void Shutdown();

    Microsoft::WRL::ComPtr<IWICImagingFactory>
        m_factory;

    bool m_comInitialized = false;
};
