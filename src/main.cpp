#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <winhttp.h>
#include <shellapi.h>
#include <string>
#include <thread>
#include <vector>

static const wchar_t* CLASS_NAME = L"DimonixBedrockWindow";
static const wchar_t* API_HOST = L"dimonix-server-minecraft.onrender.com";
static const wchar_t* STORE_URL = L"https://dimonix-developer.github.io/Minecraft-Bedrock-by-Dimonix/";
static bool g_menu = false, g_busy = false, g_hasLicense = false;
static ULONGLONG g_started = 0;
static const UINT WM_AUTH_DONE = WM_APP + 7;

static std::wstring Utf8ToWide(const std::string& value) {
    if (value.empty()) return {};
    int count = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), (int)value.size(), nullptr, 0);
    std::wstring result(count, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), (int)value.size(), result.data(), count);
    return result;
}
static std::string JsonString(const std::string& json, const std::string& key) {
    const std::string marker = "\"" + key + "\":\"";
    size_t start = json.find(marker);
    if (start == std::string::npos) return {};
    start += marker.size();
    size_t end = json.find('"', start);
    if (end == std::string::npos) return {};
    return json.substr(start, end - start);
}
static bool HttpRequest(const wchar_t* path, const wchar_t* method, const std::string& body,
                        const std::wstring& bearer, std::string& response) {
    HINTERNET session = WinHttpOpen(L"DimonixBedrock/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    HINTERNET connect = WinHttpConnect(session, API_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connect) { WinHttpCloseHandle(session); return false; }
    HINTERNET request = WinHttpOpenRequest(connect, method, path, nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!request) { WinHttpCloseHandle(connect); WinHttpCloseHandle(session); return false; }
    std::wstring headers = L"Content-Type: application/json\r\n";
    if (!bearer.empty()) headers += L"Authorization: Bearer " + bearer + L"\r\n";
    BOOL sent = WinHttpSendRequest(request, headers.c_str(), (DWORD)-1,
        body.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)body.data(),
        (DWORD)body.size(), (DWORD)body.size(), 0);
    bool ok = sent && WinHttpReceiveResponse(request, nullptr);
    if (ok) {
        DWORD available = 0;
        do {
            available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) { ok = false; break; }
            if (available == 0) break;
            std::vector<char> buffer(available);
            DWORD read = 0;
            if (!WinHttpReadData(request, buffer.data(), available, &read)) { ok = false; break; }
            response.append(buffer.data(), read);
        } while (available > 0);
        DWORD status = 0, size = sizeof(status);
        if (ok && WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                      WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
            ok = status >= 200 && status < 300;
    }
    WinHttpCloseHandle(request); WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
    return ok;
}
static bool DeviceLoginAndCheckLicense() {
    std::string start;
    if (!HttpRequest(L"/api/device/start", L"POST", "{}", L"", start)) {
        MessageBoxW(nullptr, L"Не удалось начать вход. Проверь подключение к серверу Dimonix.", L"Chatly ID", MB_OK | MB_ICONERROR);
        return false;
    }
    std::string sessionId = JsonString(start, "sessionId");
    std::string deviceSecret = JsonString(start, "deviceSecret");
    std::string userCode = JsonString(start, "userCode");
    std::string verificationUrl = JsonString(start, "verificationUrl");
    if (sessionId.empty() || deviceSecret.empty() || userCode.empty() || verificationUrl.empty()) {
        MessageBoxW(nullptr, L"Сервер вернул неполные данные входа.", L"Chatly ID", MB_OK | MB_ICONERROR);
        return false;
    }
    ShellExecuteW(nullptr, L"open", Utf8ToWide(verificationUrl).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    std::wstring prompt = L"В браузере откроется Dimonix Store. Войди через Chatly ID и подтверди запрос.\n\nСверь код с экраном игры:\n"
        + Utf8ToWide(userCode) + L"\n\nНе подтверждай запрос, если код не совпадает.";
    MessageBoxW(nullptr, prompt.c_str(), L"Вход через Chatly ID", MB_OK | MB_ICONINFORMATION);

    std::string token;
    for (int i = 0; i < 100; ++i) {
        Sleep(3000);
        std::string body = "{\"sessionId\":\"" + sessionId + "\",\"deviceSecret\":\"" + deviceSecret + "\"}";
        std::string poll;
        if (!HttpRequest(L"/api/device/poll", L"POST", body, L"", poll)) {
            MessageBoxW(nullptr, L"Не удалось проверить вход на сервере. Попробуй запустить вход заново.", L"Chatly ID", MB_OK | MB_ICONERROR);
            return false;
        }
        if (JsonString(poll, "status") == "approved") { token = JsonString(poll, "idToken"); break; }
    }
    if (token.empty()) {
        MessageBoxW(nullptr, L"Время ожидания входа истекло. Попробуй снова.", L"Chatly ID", MB_OK | MB_ICONWARNING);
        return false;
    }
    std::string me;
    if (!HttpRequest(L"/api/license/bedrock", L"GET", "", Utf8ToWide(token), me)) {
        MessageBoxW(nullptr, L"Не удалось загрузить аккаунт. Возможно, сервер ещё настраивается.", L"Dimonix", MB_OK | MB_ICONERROR);
        return false;
    }
    if (me.find("\"game\":\"bedrock\"") == std::string::npos) {
        ShellExecuteW(nullptr, L"open", STORE_URL, nullptr, nullptr, SW_SHOWNORMAL);
        MessageBoxW(nullptr, L"Chatly ID подключён, но Minecraft Bedrock by Dimonix ещё не активирована.\nОткрой Dimonix Store, создай демо-заказ и активируй код. Затем снова нажми PLAY.", L"Нужна активация", MB_OK | MB_ICONINFORMATION);
        return false;
    }
    return true;
}
static void StartAuth(HWND hwnd) {
    if (g_busy) return;
    g_busy = true; InvalidateRect(hwnd, nullptr, TRUE);
    std::thread([hwnd]() {
        bool ok = DeviceLoginAndCheckLicense();
        PostMessageW(hwnd, WM_AUTH_DONE, ok ? 1 : 0, 0);
    }).detach();
}
static void DrawTextCentered(HDC dc, const wchar_t* value, RECT r, int size, COLORREF color, int weight = FW_NORMAL) {
    HFONT font = CreateFontW(size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ old = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, color);
    DrawTextW(dc, value, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old); DeleteObject(font);
}
static void Fill(HDC dc, RECT r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color); FillRect(dc, &r, b); DeleteObject(b);
}
static void Paint(HWND hwnd, HDC dc) {
    RECT r; GetClientRect(hwnd, &r); Fill(dc, r, RGB(12, 17, 18));
    if (!g_menu) {
        RECT glow{0, r.bottom/3, r.right, r.bottom*2/3}; Fill(dc, glow, RGB(20, 53, 38));
        DrawTextCentered(dc, L"DIMONIX", RECT{0, r.bottom/2-85, r.right, r.bottom/2-20}, 54, RGB(238,255,245), FW_BOLD);
        DrawTextCentered(dc, L"MINECRAFT BEDROCK BY DIMONIX", RECT{0, r.bottom/2-10, r.right, r.bottom/2+40}, 20, RGB(159,222,183), FW_SEMIBOLD);
        DrawTextCentered(dc, L"Independent voxel sandbox project", RECT{0, r.bottom/2+55, r.right, r.bottom/2+95}, 16, RGB(170,185,178));
        return;
    }
    DrawTextCentered(dc, L"MINECRAFT BEDROCK", RECT{35,25,r.right-35,90}, 34, RGB(240,255,245), FW_BOLD);
    DrawTextCentered(dc, L"BY DIMONIX", RECT{35,80,r.right-35,125}, 18, RGB(120,220,155), FW_BOLD);
    const wchar_t* items[] = {L"PLAY", L"ACCOUNT / ACTIVATE", L"SETTINGS", L"ABOUT"};
    for (int i=0;i<4;i++) {
        RECT b{r.right/2-180, r.bottom/2-100+i*68, r.right/2+180, r.bottom/2-45+i*68};
        Fill(dc,b, i==0 ? RGB(37,130,79) : RGB(35,47,42));
        DrawTextCentered(dc,items[i],b,18,RGB(245,255,248),FW_SEMIBOLD);
    }
    DrawTextCentered(dc, g_busy ? L"Connecting to Chatly ID..." : (g_hasLicense ? L"Chatly ID connected  •  License active" : L"Sign in and activate your game in Dimonix Store"),
        RECT{20,r.bottom-55,r.right-20,r.bottom-15}, 13, RGB(145,185,153));
}
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch(msg) {
    case WM_CREATE: g_started=GetTickCount64(); SetTimer(hwnd,1,100,nullptr); return 0;
    case WM_TIMER:
        if (!g_menu && GetTickCount64()-g_started >= 1800) { g_menu=true; InvalidateRect(hwnd,nullptr,TRUE); }
        return 0;
    case WM_AUTH_DONE:
        g_busy=false; g_hasLicense=(wp==1); InvalidateRect(hwnd,nullptr,TRUE);
        if(g_hasLicense) MessageBoxW(hwnd,L"Chatly ID подключён. Лицензия Bedrock активна.\nМир игры пока находится в разработке.",L"Dimonix",MB_OK|MB_ICONINFORMATION);
        return 0;
    case WM_LBUTTONUP:
        if(g_menu&&!g_busy){
            int y=GET_Y_LPARAM(lp); RECT r; GetClientRect(hwnd,&r); int mid=r.bottom/2;
            if(y>mid-100&&y<mid-45){
                if(g_hasLicense) MessageBoxW(hwnd,L"Лицензия проверена. 3D-мир — следующий этап разработки.",L"Play",MB_OK|MB_ICONINFORMATION);
                else StartAuth(hwnd);
            } else if(y>mid-32&&y<mid+23) StartAuth(hwnd);
            else if(y>mid+36&&y<mid+91) MessageBoxW(hwnd,L"Настройки появятся в следующем обновлении.",L"Settings",MB_OK);
            else if(y>mid+104&&y<mid+159) MessageBoxW(hwnd,L"Независимый проект Dimonix. Не связан с Mojang или Microsoft.",L"About",MB_OK);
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
