// Native Microsoft Xbox 360 XDK interface prototype.
// This replaces the old solid-colour smoke test with a controller-driven IPTV shell.
// The screen is deliberately self-contained: no XenosWorks, ImGui, STL or C++11 features.

#include <xtl.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static LPDIRECT3D9 g_d3d = NULL;
static D3DDevice* g_device = NULL;
static D3DVertexDeclaration* g_vertexDecl = NULL;
static D3DVertexShader* g_vertexShader = NULL;
static D3DPixelShader* g_pixelShader = NULL;
static int g_page = 0;
static int g_selected = 0;
static WORD g_previousButtons = 0;
static char g_servers[4][256];
static int g_serverCount = 0;

struct UiVertex
{
    float x, y, z, rhw;
    D3DCOLOR color;
};

static const int SCREEN_W = 1280;
static const int SCREEN_H = 720;

static const unsigned char g_font[48][7] =
{
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}, {14,17,17,17,17,17,14},
    {4,12,4,4,4,12,4}, {0,0,0,31,0,0,0}, {0,0,0,0,0,0,0},
    {0,4,4,0,4,4,0}, {0,0,0,0,0,12,12}, {1,2,2,4,8,8,16},
    {0,0,0,0,0,0,31}, {0,4,14,31,14,4,0}, {0,0,31,0,31,0,0},
    {4,4,0,0,0,0,0}, {0,0,4,4,0,4,4}
};

static int GlyphIndex(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    if (c == '-') return 38;
    if (c == ':') return 40;
    if (c == '.') return 41;
    if (c == '/') return 42;
    if (c == '_') return 43;
    if (c == '+') return 44;
    if (c == '=') return 45;
    if (c == '\'') return 46;
    if (c == ',') return 47;
    return 39;
}

static UiVertex g_vertices[24576];
static int g_vertexCount = 0;

static void FlushRects()
{
    if (g_vertexCount == 0) return;
    D3DDevice_DrawVerticesUP(g_device, D3DPT_TRIANGLELIST,
        g_vertexCount / 3, g_vertices, sizeof(UiVertex));
    g_vertexCount = 0;
}

static void DrawRect(float x, float y, float w, float h, D3DCOLOR color)
{
    if (g_vertexCount + 6 > 24576) FlushRects();
    const float x2 = x + w;
    const float y2 = y + h;
    UiVertex* v = &g_vertices[g_vertexCount];
    v[0].x=x * (2.0f / SCREEN_W) - 1.0f;  v[0].y=1.0f - y * (2.0f / SCREEN_H);  v[0].z=0; v[0].rhw=1; v[0].color=color;
    v[1].x=x2 * (2.0f / SCREEN_W) - 1.0f; v[1].y=1.0f - y * (2.0f / SCREEN_H);  v[1].z=0; v[1].rhw=1; v[1].color=color;
    v[2].x=x2 * (2.0f / SCREEN_W) - 1.0f; v[2].y=1.0f - y2 * (2.0f / SCREEN_H); v[2].z=0; v[2].rhw=1; v[2].color=color;
    v[3].x=x * (2.0f / SCREEN_W) - 1.0f;  v[3].y=1.0f - y * (2.0f / SCREEN_H);  v[3].z=0; v[3].rhw=1; v[3].color=color;
    v[4].x=x2 * (2.0f / SCREEN_W) - 1.0f; v[4].y=1.0f - y2 * (2.0f / SCREEN_H); v[4].z=0; v[4].rhw=1; v[4].color=color;
    v[5].x=x * (2.0f / SCREEN_W) - 1.0f;  v[5].y=1.0f - y2 * (2.0f / SCREEN_H); v[5].z=0; v[5].rhw=1; v[5].color=color;
    g_vertexCount += 6;
}

static void DrawText(int x, int y, const char* text, int scale, D3DCOLOR color)
{
    int cursor = x;
    while (*text)
    {
        char c = *text++;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c == ' ')
        {
            cursor += 6 * scale;
            continue;
        }
        int index = GlyphIndex(c);
        int row;
        for (row = 0; row < 7; ++row)
        {
            int col;
            for (col = 0; col < 5; ++col)
            {
                if (g_font[index][row] & (1 << (4 - col)))
                    DrawRect((float)(cursor + col * scale),
                             (float)(y + row * scale),
                             (float)scale + 0.35f, (float)scale + 0.35f, color);
            }
        }
        cursor += 6 * scale;
    }
}

static BOOL InitializeVideo()
{
    D3DPRESENT_PARAMETERS pp;
    ZeroMemory(&pp, sizeof(pp));
    pp.BackBufferWidth = SCREEN_W;
    pp.BackBufferHeight = SCREEN_H;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferCount = 2;
    pp.MultiSampleType = D3DMULTISAMPLE_NONE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.EnableAutoDepthStencil = FALSE;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    g_d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!g_d3d) return FALSE;

    if (FAILED(g_d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, NULL,
        D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &g_device)))
    {
        g_d3d->Release();
        g_d3d = NULL;
        return FALSE;
    }

    // Xbox 360 uses programmable shaders and vertex declarations; it does
    // not expose the desktop D3D9 fixed-function FVF/lighting pipeline.
    static const D3DVERTEXELEMENT9 elements[] =
    {
        { 0,  0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
        { 0, 16, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
        D3DDECL_END()
    };

    static const char vertexSource[] =
        "struct VS_IN { float4 pos : POSITION0; float4 color : COLOR0; };"
        "struct VS_OUT { float4 pos : POSITION0; float4 color : COLOR0; };"
        "VS_OUT main(VS_IN v) { VS_OUT o; o.pos = v.pos; o.color = v.color; return o; }";

    static const char pixelSource[] =
        "float4 main(float4 color : COLOR0) : COLOR0 { return color; }";

    ID3DXBuffer* code = NULL;
    ID3DXBuffer* errors = NULL;
    HRESULT hr;

    g_vertexDecl = D3DDevice_CreateVertexDeclaration(elements);
    if (!g_vertexDecl) return FALSE;

    hr = D3DXCompileShader(vertexSource, (UINT)strlen(vertexSource),
        NULL, NULL, "main", "vs_2_0", 0, &code, &errors, NULL);
    if (FAILED(hr) || !code)
    {
        if (errors) errors->Release();
        return FALSE;
    }
    g_vertexShader = D3DDevice_CreateVertexShader(
        (const DWORD*)code->GetBufferPointer());
    code->Release();
    code = NULL;
    if (errors) { errors->Release(); errors = NULL; }
    if (!g_vertexShader) return FALSE;

    hr = D3DXCompileShader(pixelSource, (UINT)strlen(pixelSource),
        NULL, NULL, "main", "ps_2_0", 0, &code, &errors, NULL);
    if (FAILED(hr) || !code)
    {
        if (errors) errors->Release();
        return FALSE;
    }
    g_pixelShader = D3DDevice_CreatePixelShader(
        (const DWORD*)code->GetBufferPointer());
    code->Release();
    if (errors) errors->Release();
    if (!g_pixelShader) return FALSE;

    D3DDevice_SetVertexDeclaration(g_device, g_vertexDecl);
    D3DDevice_SetVertexShader(g_device, g_vertexShader);
    D3DDevice_SetPixelShader(g_device, g_pixelShader);
    D3DDevice_SetRenderState(g_device, D3DRS_ZENABLE, FALSE);
    D3DDevice_SetRenderState(g_device, D3DRS_ALPHABLENDENABLE, FALSE);
    return TRUE;
}


static void LoadServers()
{
    FILE* f = fopen("game:\\iptv_servers.txt", "r");
    char line[256];
    g_serverCount = 0;
    if (!f) return;
    while (g_serverCount < 4 && fgets(line, sizeof(line), f))
    {
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == '\n')) line[--n] = 0;
        if (n > 0)
        {
            strncpy(g_servers[g_serverCount], line, 255);
            g_servers[g_serverCount][255] = 0;
            ++g_serverCount;
        }
    }
    fclose(f);
}

static void SaveServers()
{
    FILE* f = fopen("game:\\iptv_servers.txt", "w");
    int i;
    if (!f) return;
    for (i = 0; i < g_serverCount; ++i)
    {
        fputs(g_servers[i], f);
        fputs("\r\n", f);
    }
    fclose(f);
}

static void AddServer()
{
    WCHAR input[256];
    XOVERLAPPED overlapped;
    DWORD result;
    char url[256];
    ZeroMemory(input, sizeof(input));
    ZeroMemory(&overlapped, sizeof(overlapped));
    result = XShowKeyboardUI(0, VKBD_LATIN_EMAIL, L"", L"Add IPTV Server",
        L"Enter your M3U playlist URL", input, 256, &overlapped);
    if (result != ERROR_IO_PENDING) return;
    while (!XHasOverlappedIoCompleted(&overlapped)) Sleep(10);
    if (overlapped.dwExtendedError != ERROR_SUCCESS) return;
    if (g_serverCount >= 4) return;
    ZeroMemory(url, sizeof(url));
    wcstombs(url, input, sizeof(url) - 1);
    if (url[0] == 0) return;
    strncpy(g_servers[g_serverCount], url, 255);
    g_servers[g_serverCount][255] = 0;
    ++g_serverCount;
    SaveServers();
}

static void RemoveLastServer()
{
    if (g_serverCount <= 0) return;
    --g_serverCount;
    g_servers[g_serverCount][0] = 0;
    SaveServers();
}

static BOOL Pressed(WORD buttons, WORD mask)
{
    return ((buttons & mask) != 0) && ((g_previousButtons & mask) == 0);
}

static void ReadController()
{
    XINPUT_STATE state;
    ZeroMemory(&state, sizeof(state));
    if (XInputGetState(0, &state) == ERROR_SUCCESS)
    {
        WORD b = state.Gamepad.wButtons;
        if (Pressed(b, XINPUT_GAMEPAD_DPAD_LEFT))
        {
            g_page = (g_page + 4) % 5;
            g_selected = 0;
        }
        if (Pressed(b, XINPUT_GAMEPAD_DPAD_RIGHT))
        {
            g_page = (g_page + 1) % 5;
            g_selected = 0;
        }
        if (Pressed(b, XINPUT_GAMEPAD_DPAD_UP) && g_selected > 0) --g_selected;
        if (Pressed(b, XINPUT_GAMEPAD_DPAD_DOWN) && g_selected < 4) ++g_selected;
        if (Pressed(b, XINPUT_GAMEPAD_A))
        {
            if (g_page == 4 && g_selected == 0) AddServer();
            else if (g_page == 4 && g_selected == 1) RemoveLastServer();
            else if (g_page == 0)
            {
                if (g_selected == 0) g_page = 1;
                else if (g_selected == 1) g_page = 2;
                else if (g_selected == 2) g_page = 3;
                else g_page = 4;
                g_selected = 0;
            }
            else if (g_page == 1 && g_selected == 1)
            {
                g_page = 4;
                g_selected = 0;
            }
        }
        if (Pressed(b, XINPUT_GAMEPAD_B)) g_selected = 0;
        g_previousButtons = b;
    }
    else
    {
        g_previousButtons = 0;
    }
}

static const char* PageName(int page)
{
    static const char* names[5] = { "HOME", "LIVE TV", "GUIDE", "FAVORITES", "SETTINGS" };
    return names[page];
}

static void DrawMenuRow(int y, const char* title, const char* detail, BOOL selected)
{
    D3DCOLOR bg = selected ? D3DCOLOR_ARGB(255, 28, 73, 112) : D3DCOLOR_ARGB(255, 20, 31, 49);
    DrawRect(72, (float)y, 690, 76, bg);
    if (selected) DrawRect(72, (float)y, 5, 76, D3DCOLOR_ARGB(255, 38, 190, 220));
    DrawText(100, y + 14, title, 2, D3DCOLOR_ARGB(255, 240, 246, 255));
    DrawText(100, y + 43, detail, 1, D3DCOLOR_ARGB(255, 150, 174, 199));
}

static void DrawInterface()
{
    D3DCOLOR white = D3DCOLOR_ARGB(255, 239, 245, 252);
    D3DCOLOR muted = D3DCOLOR_ARGB(255, 139, 161, 185);
    D3DCOLOR cyan = D3DCOLOR_ARGB(255, 44, 198, 218);

    DrawRect(0, 0, 1280, 720, D3DCOLOR_ARGB(255, 9, 14, 26));
    DrawRect(0, 0, 1280, 92, D3DCOLOR_ARGB(255, 15, 25, 41));
    DrawRect(0, 90, 1280, 2, D3DCOLOR_ARGB(255, 31, 54, 78));
    DrawText(64, 28, "IPTV 360", 4, white);
    DrawText(930, 34, "XBOX 360 EDITION", 1, muted);

    // Navigation tabs.
    const int tabX[5] = { 72, 270, 480, 670, 900 };
    int i;
    for (i = 0; i < 5; ++i)
    {
        D3DCOLOR c = (i == g_page) ? cyan : muted;
        DrawText(tabX[i], 120, PageName(i), 2, c);
        if (i == g_page) DrawRect((float)tabX[i], 145, 110, 3, cyan);
    }

    DrawText(72, 184, PageName(g_page), 3, white);
    DrawText(72, 230, "SELECT AN ITEM WITH THE D PAD", 1, muted);

    if (g_page == 0)
    {
        DrawMenuRow(280, "LIVE TV", "Browse channels from your playlist source", g_selected == 0);
        DrawMenuRow(370, "TV GUIDE", "Program listings and schedules", g_selected == 1);
        DrawMenuRow(460, "FAVORITES", "Your saved channels", g_selected == 2);
        DrawMenuRow(550, "SOURCES", "Configure an M3U playlist or IPTV server", g_selected == 3);
    }
    else if (g_page == 1)
    {
        int s;
        DrawText(820, 260, "SAVED SERVERS", 2, cyan);
        if (g_serverCount == 0)
        {
            DrawMenuRow(280, "NO SERVERS", "Open Settings then Add M3U Server", g_selected == 0);
        }
        else
        {
            for (s = 0; s < g_serverCount; ++s)
            {
                char label[32];
                sprintf(label, "SERVER %d", s + 1);
                DrawMenuRow(280 + s * 86, label, "M3U SOURCE SAVED", g_selected == s);
            }
        }
        DrawText(820, 365, "PLAYER", 2, muted);
        DrawText(820, 405, "NOT CONNECTED", 2, muted);
    }
    else if (g_page == 2)
    {
        DrawMenuRow(280, "PROGRAM GUIDE", "XMLTV guide data will appear here", g_selected == 0);
        DrawMenuRow(370, "NOW PLAYING", "No schedule data loaded", g_selected == 1);
        DrawMenuRow(460, "UP NEXT", "No schedule data loaded", g_selected == 2);
    }
    else if (g_page == 3)
    {
        DrawMenuRow(280, "YOUR FAVORITES", "Favorite channels will appear here", g_selected == 0);
        DrawMenuRow(370, "TIP", "Press A on a channel to save it later", g_selected == 1);
    }
    else
    {
        DrawMenuRow(280, "ADD M3U SERVER", "Enter a playlist URL with the Xbox on-screen keyboard", g_selected == 0);
        DrawMenuRow(370, "REMOVE LAST SERVER", "Remove the most recently saved playlist", g_selected == 1);
        DrawMenuRow(460, "SAVED SERVERS", "Press Live TV to see saved playlist entries", g_selected == 2);
        DrawMenuRow(550, "NETWORK", "Uses your Xbox network connection", g_selected == 3);
        {
            char countText[32];
            sprintf(countText, "SAVED: %d OF 4", g_serverCount);
            DrawText(820, 310, countText, 2, cyan);
        }
    }

    DrawRect(0, 674, 1280, 46, D3DCOLOR_ARGB(255, 15, 25, 41));
    DrawText(72, 692, "D PAD  NAVIGATE", 1, muted);
    DrawText(390, 692, "A  SELECT", 1, muted);
    DrawText(590, 692, "B  BACK", 1, muted);
    DrawText(1000, 692, "IPTV 360  PROTOTYPE", 1, cyan);
}

void __cdecl main()
{
    LoadServers();
    if (!InitializeVideo())
    {
        for (;;) Sleep(1000);
    }

    for (;;)
    {
        ReadController();
        D3DDevice_Clear(g_device, 0, NULL, D3DCLEAR_TARGET,
            D3DCOLOR_ARGB(255, 9, 14, 26), 1.0f, 0, FALSE);
        D3DDevice_BeginScene(g_device);
        g_vertexCount = 0;
        DrawInterface();
        FlushRects();
        D3DDevice_EndScene(g_device);
        D3DDevice_Present(g_device);
    }
}
