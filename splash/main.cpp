#define UNICODE
#define _UNICODE
#include <windows.h>
#include <string>

static const wchar_t* WINDOW_CLASS = L"DimonixBedrockSplashWindow";

static void Fill(HDC dc, const RECT& rect, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
}

static void Text(HDC dc, const wchar_t* value, RECT rect, int size, COLORREF color, int weight) {
    HFONT font = CreateFontW(size, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, value, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old);
    DeleteObject(font);
}

static void Paint(HWND hwnd, HDC target) {
    RECT r{};
    GetClientRect(hwnd, &r);
    const int width = r.right, height = r.bottom;

    HDC buffer = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, width, height);
    HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);

    Fill(buffer, r, RGB(9, 17, 14));

    for (int y = 0; y < height; y += 3) {
        int t = y * 24 / (height ? height : 1);
        COLORREF c = RGB(9 + t / 3, 25 + t, 19 + t / 2);
        RECT band{0, y, width, (y + 3 < height ? y + 3 : height)};
        Fill(buffer, band, c);
    }

    RECT panel{width / 2 - 280, height / 2 - 170, width / 2 + 280, height / 2 + 170};
    HBRUSH panelBrush = CreateSolidBrush(RGB(15, 35, 26));
    HPEN panelPen = CreatePen(PS_SOLID, 1, RGB(62, 116, 79));
    HGDIOBJ oldBrush = SelectObject(buffer, panelBrush);
    HGDIOBJ oldPen = SelectObject(buffer, panelPen);
    RoundRect(buffer, panel.left, panel.top, panel.right, panel.bottom, 28, 28);
    SelectObject(buffer, oldBrush); SelectObject(buffer, oldPen);
    DeleteObject(panelBrush); DeleteObject(panelPen);

    POINT cube[6] = {
        {width/2, height/2-104}, {width/2+52, height/2-74},
        {width/2+52, height/2-16}, {width/2, height/2+14},
        {width/2-52, height/2-16}, {width/2-52, height/2-74}
    };
    HBRUSH cubeBrush = CreateSolidBrush(RGB(80, 190, 112));
    HPEN cubePen = CreatePen(PS_SOLID, 3, RGB(198, 255, 211));
    oldBrush = SelectObject(buffer, cubeBrush); oldPen = SelectObject(buffer, cubePen);
    Polygon(buffer, cube, 6);
    MoveToEx(buffer, width/2, height/2-104, nullptr);
    LineTo(buffer, width/2, height/2+14);
    MoveToEx(buffer, width/2-52, height/2-74, nullptr);
    LineTo(buffer, width/2, height/2-44);
    LineTo(buffer, width/2+52, height/2-74);
    SelectObject(buffer, oldBrush); SelectObject(buffer, oldPen);
    DeleteObject(cubeBrush); DeleteObject(cubePen);

    Text(buffer, L"DIMONIX", RECT{0, height/2+36, width, height/2+91}, 42, RGB(245,255,247), FW_BOLD);
    Text(buffer, L"MINECRAFT BEDROCK BY DIMONIX", RECT{0, height/2+88, width, height/2+128}, 16, RGB(154,231,177), FW_SEMIBOLD);
    Text(buffer, L"ЗАПУСК ИГРЫ", RECT{0, height/2+137, width, height/2+169}, 12, RGB(190,207,194), FW_NORMAL);

    BitBlt(target, 0, 0, width, height, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, 1, 2200, nullptr);
        return 0;
    case WM_TIMER:
        KillTimer(hwnd, 1);
        DestroyWindow(hwnd);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        Paint(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = WINDOW_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&wc)) return 1;

    const int width = 760, height = 480;
    RECT rect{0, 0, width, height};
    AdjustWindowRect(&rect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
    HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW, WINDOW_CLASS, L"Dimonix • Minecraft Bedrock",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
