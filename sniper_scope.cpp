#include <windows.h>

#pragma comment(linker, "/SUBSYSTEM:WINDOWS")

#define HOTKEY_EXIT 1
#define WIN_SIZE 300
#define ZOOM_STEP 0.5f

float g_zoomFactor = 2.0f;
int g_screenWidth, g_screenHeight;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_MOUSEWHEEL: {
        short zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        if (zDelta > 0) g_zoomFactor += ZOOM_STEP;
        else if (g_zoomFactor > 1.0f) g_zoomFactor -= ZOOM_STEP;
        return 0;
    }
    case WM_HOTKEY:
        if (wParam == HOTKEY_EXIT) PostQuitMessage(0);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    SetProcessDPIAware();

    g_screenWidth = GetSystemMetrics(SM_CXSCREEN);
    g_screenHeight = GetSystemMetrics(SM_CYSCREEN);

    const wchar_t CLASS_NAME[] = L"SniperScopeClass";
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        CLASS_NAME, L"Sniper Scope", WS_POPUP,
        0, 0, WIN_SIZE, WIN_SIZE,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = WIN_SIZE;
    bmi.bmiHeader.biHeight = -WIN_SIZE;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* pBits = NULL;
    HBITMAP hBitmap = CreateDIBSection(hdcScreen, &bmi, DIB_RGB_COLORS, &pBits, NULL, 0);
    SelectObject(hdcMem, hBitmap);

    RegisterHotKey(hwnd, HOTKEY_EXIT, MOD_CONTROL | MOD_ALT, 'Q');
    ShowWindow(hwnd, SW_SHOW);

    POINT pt;
    GetCursorPos(&pt);
    int lastX = -1, lastY = -1;
    float lastZoom = -1.0f;

    MSG msg = { 0 };
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else {
            GetCursorPos(&pt);

            if (pt.x != lastX || pt.y != lastY || g_zoomFactor != lastZoom) {
                lastX = pt.x;
                lastY = pt.y;
                lastZoom = g_zoomFactor;

                int winX = pt.x + 15;
                int winY = pt.y + 15;
                if (winX + WIN_SIZE > g_screenWidth)  winX = g_screenWidth - WIN_SIZE;
                if (winY + WIN_SIZE > g_screenHeight) winY = g_screenHeight - WIN_SIZE;
                if (winX < 0) winX = 0;
                if (winY < 0) winY = 0;

                SetWindowPos(hwnd, HWND_TOPMOST, winX, winY, WIN_SIZE, WIN_SIZE, SWP_NOACTIVATE);

                HBRUSH hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));
                RECT rect = { 0, 0, WIN_SIZE, WIN_SIZE };
                FillRect(hdcMem, &rect, hBlackBrush);
                DeleteObject(hBlackBrush);

                HRGN hRgn = CreateEllipticRgn(1, 1, WIN_SIZE - 1, WIN_SIZE - 1);
                SelectClipRgn(hdcMem, hRgn);

                SetStretchBltMode(hdcMem, COLORONCOLOR);

                int srcWidth = (int)(WIN_SIZE / g_zoomFactor);
                int srcHeight = (int)(WIN_SIZE / g_zoomFactor);
                if (srcWidth < 1) srcWidth = 1;
                if (srcHeight < 1) srcHeight = 1;

                int srcX = pt.x - (srcWidth / 2);
                int srcY = pt.y - (srcHeight / 2);

                if (srcX < 0) srcX = 0;
                if (srcY < 0) srcY = 0;
                if (srcX + srcWidth > g_screenWidth)  srcX = g_screenWidth - srcWidth;
                if (srcY + srcHeight > g_screenHeight) srcY = g_screenHeight - srcHeight;

                StretchBlt(hdcMem, 0, 0, WIN_SIZE, WIN_SIZE, hdcScreen, srcX, srcY, srcWidth, srcHeight, SRCCOPY);

                HBRUSH hNullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
                SelectObject(hdcMem, hNullBrush);

                HPEN hPen = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
                SelectObject(hdcMem, hPen);

                int center = WIN_SIZE / 2;
                MoveToEx(hdcMem, center, center - 15, NULL); LineTo(hdcMem, center, center - 3);
                MoveToEx(hdcMem, center, center + 3, NULL);  LineTo(hdcMem, center, center + 15);
                MoveToEx(hdcMem, center - 15, center, NULL); LineTo(hdcMem, center - 3, center);
                MoveToEx(hdcMem, center + 3, center, NULL);  LineTo(hdcMem, center + 15, center);

                HPEN hCirclePen = CreatePen(PS_SOLID, 2, RGB(150, 150, 150));
                SelectObject(hdcMem, hCirclePen);
                Ellipse(hdcMem, 1, 1, WIN_SIZE - 1, WIN_SIZE - 1);

                DeleteObject(hPen);
                DeleteObject(hCirclePen);
                SelectClipRgn(hdcMem, NULL);
                DeleteObject(hRgn);

                POINT ptSrc = { 0, 0 };
                SIZE sizeWnd = { WIN_SIZE, WIN_SIZE };
                POINT ptDst = { winX, winY };

                BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
                UpdateLayeredWindow(hwnd, hdcScreen, &ptDst, &sizeWnd, hdcMem, &ptSrc, 0, &blend, ULW_ALPHA);
            }
        }
    }

    UnregisterHotKey(hwnd, HOTKEY_EXIT);
    DeleteObject(hBitmap);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);
    return 0;
}

// 屏幕放大狙击镜 Overlay
// 鼠标移动 -> 镜筒跟随
// 鼠标滚轮 -> 缩放 (1.0x ~ 8.0x)
// Ctrl+Alt+Q -> 退出
//
// 关键点：分层窗口用 ULW_ALPHA 时必须自己写 Alpha 字节，
// GDI 画图(LineTo/FillRect)不会写 Alpha，所以圆/描边/十字线全部逐像素生成。

