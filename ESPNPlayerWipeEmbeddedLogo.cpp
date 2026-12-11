// ESPNPlayerWipeEmbeddedLogo.cpp : DirectShow filter for a wipe transition with embedded logo.
// Typically used in video players or broadcasting software to overlay a logo during transitions.

#include <streams.h>
#include <initguid.h>
#include <d3d9.h>
#include <d3dx9.h>

// {GUID for the filter: 5A6E84F0-8E2A-4D1A-9F3A-123456789ABC}
DEFINE_GUID(CLSID_ESPNPlayerWipeEmbeddedLogo,
0x5a6e84f0, 0x8e2a, 0x4d1a, 0x9f, 0x3a, 0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc);

// Filter name
const WCHAR g_wszName[] = L"ESPN Player Wipe Embedded Logo";

// Logo texture file path (configurable via property page or registry)
WCHAR g_wszLogoPath[MAX_PATH] = L"logo.png";

// Wipe direction (0 = horizontal, 1 = vertical)
int g_wipeDirection = 0;

// Wipe progress (0.0 to 1.0)
float g_wipeProgress = 0.0f;

// Direct3D resources
IDirect3DDevice9* g_pD3DDevice = nullptr;
IDirect3DTexture9* g_pLogoTexture = nullptr;

//-----------------------------------------------------------------------------
// CESPNPlayerWipeEmbeddedLogo: The filter class
//-----------------------------------------------------------------------------
class CESPNPlayerWipeEmbeddedLogo : public CTransformFilter {
public:
    static CUnknown* WINAPI CreateInstance(LPUNKNOWN punk, HRESULT* phr);
    STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void** ppv);
    
    DECLARE_IUNKNOWN;
    
    // Override to transform the video frame
    HRESULT Transform(IMediaSample* pIn, IMediaSample* pOut);
    HRESULT CheckInputType(const CMediaType* mtIn);
    HRESULT SetMediaType(PIN_DIRECTION direction, const CMediaType* pmt);
    HRESULT BreakConnect(PIN_DIRECTION dir);
    
private:
    CESPNPlayerWipeEmbeddedLogo(LPUNKNOWN punk, HRESULT* phr);
    ~CESPNPlayerWipeEmbeddedLogo();
    
    HRESULT LoadLogoTexture();
    void RenderWipe(IMediaSample* pSample);
};

//-----------------------------------------------------------------------------
// CreateInstance: Factory method
//-----------------------------------------------------------------------------
CUnknown* WINAPI CESPNPlayerWipeEmbeddedLogo::CreateInstance(LPUNKNOWN punk, HRESULT* phr) {
    CESPNPlayerWipeEmbeddedLogo* pNewObject = new CESPNPlayerWipeEmbeddedLogo(punk, phr);
    if (pNewObject == nullptr) {
        *phr = E_OUTOFMEMORY;
    }
    return pNewObject;
}

//-----------------------------------------------------------------------------
// Constructor
//-----------------------------------------------------------------------------
CESPNPlayerWipeEmbeddedLogo::CESPNPlayerWipeEmbeddedLogo(LPUNKNOWN punk, HRESULT* phr)
    : CTransformFilter(g_wszName, punk, CLSID_ESPNPlayerWipeEmbeddedLogo) {
    *phr = S_OK;
}

//-----------------------------------------------------------------------------
// Destructor
//-----------------------------------------------------------------------------
CESPNPlayerWipeEmbeddedLogo::~CESPNPlayerWipeEmbeddedLogo() {
    if (g_pLogoTexture) g_pLogoTexture->Release();
    if (g_pD3DDevice) g_pD3DDevice->Release();
}

//-----------------------------------------------------------------------------
// CheckInputType: Validate the input media type
//-----------------------------------------------------------------------------
HRESULT CESPNPlayerWipeEmbeddedLogo::CheckInputType(const CMediaType* mtIn) {
    if (mtIn->majortype != MEDIATYPE_Video) {
        return VFW_E_TYPE_NOT_ACCEPTED;
    }
    return S_OK;
}

//-----------------------------------------------------------------------------
// SetMediaType: Called when the media type is set
//-----------------------------------------------------------------------------
HRESULT CESPNPlayerWipeEmbeddedLogo::SetMediaType(PIN_DIRECTION direction, const CMediaType* pmt) {
    if (direction == PINDIR_INPUT) {
        // Initialize Direct3D here (omitted for brevity)
    }
    return S_OK;
}

//-----------------------------------------------------------------------------
// BreakConnect: Clean up resources
//-----------------------------------------------------------------------------
HRESULT CESPNPlayerWipeEmbeddedLogo::BreakConnect(PIN_DIRECTION dir) {
    if (g_pLogoTexture) {
        g_pLogoTexture->Release();
        g_pLogoTexture = nullptr;
    }
    return S_OK;
}

//-----------------------------------------------------------------------------
// LoadLogoTexture: Load the logo texture from file
//-----------------------------------------------------------------------------
HRESULT CESPNPlayerWipeEmbeddedLogo::LoadLogoTexture() {
    if (!g_pD3DDevice) return E_FAIL;
    
    // Load the logo texture (e.g., from g_wszLogoPath)
    HRESULT hr = D3DXCreateTextureFromFile(g_pD3DDevice, g_wszLogoPath, &g_pLogoTexture);
    if (FAILED(hr)) {
        return hr;
    }
    return S_OK;
}

//-----------------------------------------------------------------------------
// Transform: Process the video frame
//-----------------------------------------------------------------------------
HRESULT CESPNPlayerWipeEmbeddedLogo::Transform(IMediaSample* pIn, IMediaSample* pOut) {
    // Copy the input sample to the output
    BYTE* pInBuffer, *pOutBuffer;
    pIn->GetPointer(&pInBuffer);
    pOut->GetPointer(&pOutBuffer);
    memcpy(pOutBuffer, pInBuffer, pIn->GetSize());
    
    // Render the wipe and logo
    RenderWipe(pOut);
    
    return S_OK;
}

//-----------------------------------------------------------------------------
// RenderWipe: Apply the wipe transition and logo
//-----------------------------------------------------------------------------
void CESPNPlayerWipeEmbeddedLogo::RenderWipe(IMediaSample* pSample) {
    if (!g_pD3DDevice || !g_pLogoTexture) return;
    
    // Lock the video frame for Direct3D rendering
    D3DLOCKED_RECT lockedRect;
    IDirect3DSurface9* pSurface = nullptr;
    HRESULT hr = g_pD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &pSurface);
    if (FAILED(hr)) return;
    
    hr = pSurface->LockRect(&lockedRect, nullptr, D3DLOCK_DISCARD);
    if (FAILED(hr)) {
        pSurface->Release();
        return;
    }
    
    // Render the wipe transition (simplified: horizontal slide)
    BYTE* pBits = (BYTE*)lockedRect.pBits;
    int width = lockedRect.Pitch / 4; // Assuming 32-bit video
    
    for (int y = 0; y < lockedRect.Pitch / 4; y++) {
        for (int x = 0; x < width; x++) {
            if (g_wipeDirection == 0) { // Horizontal wipe
                if (x < g_wipeProgress * width) {
                    // Overlay the logo (simplified: blend with logo texture)
                    // In a real implementation, you would sample the logo texture here
                    pBits[y * lockedRect.Pitch + x * 4 + 0] = 255; // Blue
                    pBits[y * lockedRect.Pitch + x * 4 + 1] = 0;   // Green
                    pBits[y * lockedRect.Pitch + x * 4 + 2] = 0;   // Red
                }
            }
        }
    }
    
    pSurface->UnlockRect();
    pSurface->Release();
}

//-----------------------------------------------------------------------------
// DllRegisterServer: Register the filter
//-----------------------------------------------------------------------------
STDAPI DllRegisterServer() {
    return AMovieDllRegisterServer2(TRUE);
}

//-----------------------------------------------------------------------------
// DllUnregisterServer: Unregister the filter
//-----------------------------------------------------------------------------
STDAPI DllUnregisterServer() {
    return AMovieDllRegisterServer2(FALSE);
}