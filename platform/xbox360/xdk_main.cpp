// Official Microsoft Xbox 360 XDK bootstrap.
// This is intentionally separate from main.cpp, which is the XenosWorks renderer.
// It verifies that the stock XDK compiler, linker and XEX image step are wired up.

#include <xtl.h>
#include <d3d9.h>

static LPDIRECT3D9 g_d3d = NULL;
static D3DDevice* g_device = NULL;

static BOOL InitializeVideo()
{
    D3DPRESENT_PARAMETERS pp;
    ZeroMemory(&pp, sizeof(pp));

    pp.BackBufferWidth = 1280;
    pp.BackBufferHeight = 720;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferCount = 2;
    pp.MultiSampleType = D3DMULTISAMPLE_NONE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.EnableAutoDepthStencil = FALSE;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    g_d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (g_d3d == NULL)
        return FALSE;

    if (FAILED(g_d3d->CreateDevice(
        D3DADAPTER_DEFAULT,
        D3DDEVTYPE_HAL,
        NULL,
        D3DCREATE_HARDWARE_VERTEXPROCESSING,
        &pp,
        &g_device)))
    {
        g_d3d->Release();
        g_d3d = NULL;
        return FALSE;
    }

    return TRUE;
}

void __cdecl main()
{
    if (!InitializeVideo())
    {
        for (;;)
            Sleep(1000);
    }

    // XDK smoke-test screen. The full IPTV interface still needs its
    // XenosWorks GPU/ImGui renderer ported to the Microsoft XDK.
    for (;;)
    {
        g_device->Clear(
            0,
            NULL,
            D3DCLEAR_TARGET,
            D3DCOLOR_ARGB(255, 9, 14, 26),
            1.0f,
            0);

        g_device->BeginScene();
        g_device->EndScene();
        g_device->Present(NULL, NULL, NULL, NULL);
    }
}
