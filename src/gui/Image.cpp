#include "gui/Image.h"

#include <imgui.h>
#include <wincodec.h>

#include <vector>

using Microsoft::WRL::ComPtr;

void CImage::Draw(float width, float height) {
    const UINT pixelWidth = static_cast<UINT>(width + 0.5f);
    const UINT pixelHeight = static_cast<UINT>(height + 0.5f);
    if (pixelWidth != m_width || pixelHeight != m_height) {
        m_width = pixelWidth;
        m_height = pixelHeight;
        Load(pixelWidth, pixelHeight);
    }

    const ImVec2 size(static_cast<float>(pixelWidth), static_cast<float>(pixelHeight));
    if (m_view) {
        ImGui::Image(static_cast<ImTextureID>(reinterpret_cast<uintptr_t>(m_view.Get())), size);
    }
    else {
        ImGui::Dummy(size);
    }
}

bool CImage::Load(UINT width, UINT height) {
    m_view.Reset();
    const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(m_resourceId), MAKEINTRESOURCEW(10)); // RT_RCDATA
    if (!resource) {
        return false;
    }

    void* pBytes = LockResource(LoadResource(nullptr, resource));
    const DWORD size = SizeofResource(nullptr, resource);

    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> premultiplied;
    ComPtr<IWICBitmapScaler> scaler;
    ComPtr<IWICFormatConverter> straight;
    const bool decoded = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.GetAddressOf())))
        && SUCCEEDED(factory->CreateStream(stream.GetAddressOf()))
        && SUCCEEDED(stream->InitializeFromMemory(static_cast<BYTE*>(pBytes), size))
        && SUCCEEDED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.GetAddressOf()))
        && SUCCEEDED(decoder->GetFrame(0, frame.GetAddressOf()))
        && SUCCEEDED(factory->CreateFormatConverter(premultiplied.GetAddressOf()))
        && SUCCEEDED(premultiplied->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))
        && SUCCEEDED(factory->CreateBitmapScaler(scaler.GetAddressOf()))
        && SUCCEEDED(scaler->Initialize(premultiplied.Get(), width, height, WICBitmapInterpolationModeFant))
        && SUCCEEDED(factory->CreateFormatConverter(straight.GetAddressOf()))
        && SUCCEEDED(straight->Initialize(scaler.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom));
    if (!decoded) {
        return false;
    }

    std::vector<BYTE> pixels(static_cast<size_t>(width) * height * 4);
    if (FAILED(straight->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data()))) {
        return false;
    }

    D3D11_TEXTURE2D_DESC description = {};
    description.Width = width;
    description.Height = height;
    description.MipLevels = 1;
    description.ArraySize = 1;
    description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.Usage = D3D11_USAGE_IMMUTABLE;
    description.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA data = {};
    data.pSysMem = pixels.data();
    data.SysMemPitch = width * 4;

    ComPtr<ID3D11Texture2D> texture;
    return SUCCEEDED(m_pDevice->CreateTexture2D(&description, &data, texture.GetAddressOf())) && SUCCEEDED(m_pDevice->CreateShaderResourceView(texture.Get(), nullptr, m_view.GetAddressOf()));
}
