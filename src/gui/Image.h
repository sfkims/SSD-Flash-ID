#pragma once

#include "platform/WinHandle.h"

#include <d3d11.h>
#include <wrl/client.h>

class CImage {
public:
    CImage(ID3D11Device* pDevice, int resourceId) : m_pDevice(pDevice), m_resourceId(resourceId) { }

    void Draw(float width, float height); // screen pixels

private:
    bool Load(UINT width, UINT height);

    ID3D11Device* m_pDevice;
    int m_resourceId;
    UINT m_width = 0, m_height = 0;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_view;
};
