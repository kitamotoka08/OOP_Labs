#include <windows.h>
#include <vector>
#include <string>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include "Lab6Protocol.h"

namespace {
    int g_n = 0;
    std::vector<int> g_mat;

    bool SetClipboardText(HWND hWnd, const std::wstring& text) {
        if (!OpenClipboard(hWnd)) return false;
        EmptyClipboard();
        size_t bytes = (text.size() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!hMem) { CloseClipboard(); return false; }
        void* dst = GlobalLock(hMem);
        memcpy(dst, text.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
        CloseClipboard();
        return true;
    }

    void GenerateAndPublish(HWND hWnd, int n, int minV, int maxV) {
        if (n <= 0) return;
        if (minV > maxV) { int t = minV; minV = maxV; maxV = t; }
        g_n = n;
        g_mat.resize(static_cast<size_t>(n) * n);
        int span = maxV - minV + 1;
        for (int i = 0; i < n * n; ++i) {
            g_mat[i] = minV + (span > 0 ? (std::rand() % span) : 0);
        }

        std::wostringstream oss;
        oss << n << L"\n";
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                if (c) oss << L' ';
                oss << g_mat[r * n + c];
            }
            oss << L'\n';
        }
        SetClipboardText(hWnd, oss.str());
        InvalidateRect(hWnd, nullptr, TRUE);

        HWND hObj3 = FindWindowW(kClassObject3, nullptr);
        if (hObj3) {
            PostMessageW(hObj3, WM_LAB6_CALC_DET, 0, 0);
        }
    }

    LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_COPYDATA: {
            auto* cds = reinterpret_cast<COPYDATASTRUCT*>(lParam);
            if (cds && cds->dwData == COPYDATA_PARAMS && cds->lpData) {
                auto* p = static_cast<Lab6Params*>(cds->lpData);
                GenerateAndPublish(hWnd, p->n, p->minVal, p->maxVal);
                return TRUE;
            }
            return FALSE;
        }
        case WM_LAB6_SHUTDOWN:
            DestroyWindow(hWnd);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hWnd, &ps);
            const wchar_t* title = L"Object2: Матриця n x n (у буфері обміну)";
            TextOutW(hdc, 12, 10, title, lstrlenW(title));

            HFONT hOldFont = (HFONT)SelectObject(hdc, GetStockObject(ANSI_FIXED_FONT));
            for (int r = 0; r < g_n; ++r) {
                std::wstring line;
                for (int c = 0; c < g_n; ++c) {
                    wchar_t cell[32];
                    swprintf_s(cell, L"%6d", g_mat[r * g_n + c]);
                    line += cell;
                }
                TextOutW(hdc, 12, 38 + r * 24, line.c_str(), static_cast<int>(line.size()));
            }
            SelectObject(hdc, hOldFont);
            EndPaint(hWnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hWnd, msg, wParam, lParam);
        }
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassObject2;
    RegisterClassExW(&wc);

    HWND hWnd = CreateWindowExW(0, kClassObject2, L"Object2 — Матриця",
        WS_OVERLAPPEDWINDOW, 100, 100, 460, 340,
        nullptr, nullptr, hInst, nullptr);
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}