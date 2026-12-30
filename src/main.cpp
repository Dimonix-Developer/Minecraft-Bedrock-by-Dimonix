#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <string>

static const wchar_t* CLASS_NAME = L"DimonixBedrockWindow";
static bool g_menu = false;
static ULONGLONG g_started = 0;

static void DrawTextCentered(HDC dc, const wchar_t* value, RECT r, int size, COLORREF color, int weight = FW_NORMAL) {
    HFONT font = CreateFontW(size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, value, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old);
    DeleteObject(font);
}
static void Fill(HDC dc, RECT r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color); FillRect(dc, &r, b); DeleteObject(b);
}
static void Paint(HWND hwnd, HDC dc) {
    RECT r; GetClientRect(hwnd, &r);
    Fill(dc, r, RGB(12, 17, 18));
    if (!g_menu) {
        RECT glow{0, r.bottom/3, r.right, r.bottom*2/3};
        Fill(dc, glow, RGB(20, 53, 38));
        DrawTextCentered(dc, L"DIMONIX", RECT{0, r.bottom/2-85, r.right, r.bottom/2-20}, 54, RGB(238,255,245), FW_BOLD);
        DrawTextCentered(dc, L"MINECRAFT BEDROCK BY DIMONIX", RECT{0, r.bottom/2-10, r.right, r.bottom/2+40}, 20, RGB(159,222,183), FW_SEMIBOLD);
        DrawTextCentered(dc, L"Independent voxel sandbox project", RECT{0, r.bottom/2+55, r.right, r.bottom/2+95}, 16, RGB(170,185,178));
        return;
    }
    DrawTextCentered(dc, L"MINECRAFT BEDROCK", RECT{35,35,r.right-35,105}, 34, RGB(240,255,245), FW_BOLD);
    DrawTextCentered(dc, L"BY DIMONIX", RECT{35,95,r.right-35,145}, 18, RGB(120,220,155), FW_BOLD);
    const wchar_t* items[] = {L"PLAY", L"SETTINGS", L"ABOUT"};
    for (int i=0;i<3;i++) {
        RECT b{r.right/2-155, r.bottom/2-55+i*75, r.right/2+155, r.bottom/2+5+i*75};
        Fill(dc,b, i==0 ? RGB(37,130,79) : RGB(35,47,42));
        DrawTextCentered(dc,items[i],b,20,RGB(245,255,248),FW_SEMIBOLD);
    }
    DrawTextCentered(dc, L"Windows prototype  •  Android planned  •  Xbox subject to official access",
        RECT{20,r.bottom-55,r.right-20,r.bottom-15}, 13, RGB(145,165,153));
}
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch(msg) {
    case WM_CREATE: g_started=GetTickCount64(); SetTimer(hwnd,1,100, nullptr); return 0;
    case WM_TIMER:
        if (!g_menu && GetTickCount64()-g_started >= 2200) { g_menu=true; InvalidateRect(hwnd,nullptr,TRUE); }
        return 0;
    case WM_LBUTTONUP:
        if (g_menu) {
            int y=GET_Y_LPARAM(lp), h=0; RECT r; GetClientRect(hwnd,&r); h=r.bottom;
            if (y>h/2-55 && y<h/2+5) MessageBoxW(hwnd,L"The 3D world prototype is the next development milestone.",L"Play",MB_OK|MB_ICONINFORMATION);
            else if (y>h/2+20 && y<h/2+95) MessageBoxW(hwnd,L"Settings will be added in a later milestone.",L"Settings",MB_OK);
            else if (y>h/2+95 && y<h/2+170) MessageBoxW(hwnd,L"An independent Dimonix project. Not affiliated with Mojang or Microsoft.",L"About",MB_OK);
        } return 0;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); Paint(hwnd,dc); EndPaint(hwnd,&ps); return 0; }
    case WM_DESTROY: KillTimer(hwnd,1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE, PWSTR,int show) {
    WNDCLASSW wc{}; wc.lpfnWndProc=WndProc; wc.hInstance=instance; wc.lpszClassName=CLASS_NAME;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassW(&wc)) return 1;
    HWND hwnd=CreateWindowExW(0,CLASS_NAME,L"Minecraft Bedrock by Dimonix",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,1000,680,nullptr,nullptr,instance,nullptr);
    if(!hwnd) return 1;
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG msg{}; while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return (int)msg.wParam;
}
