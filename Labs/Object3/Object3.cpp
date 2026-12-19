#include <windows.h>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include "Lab6Protocol.h"

namespace {
    bool g_hasDet = false;
    double g_det = 0.0;
    int g_n = 0;

    bool TryReadClipboardMatrix(HWND hWnd, int& outN, std::vector<double>& outMat) {
        if (!OpenClipboard(hWnd)) return false;
        HANDLE hData = GetClipboardData(CF_UNICODETEXT);
        if (!hData) { CloseClipboard(); return false; }
        const wchar_t* raw = static_cast<const wchar_t*>(GlobalLock(hData));
        if (!raw) { CloseClipboard(); return false; }
        std::wstring text(raw);
        GlobalUnlock(hData);
        CloseClipboard();

        std::wistringstream iss(text);
        if (!(iss >> outN) || outN <= 0 || outN > 12) return false;
        outMat.resize(static_cast<size_t>(outN) * outN);
        for (int i = 0; i < outN * outN; ++i) {
            if (!(iss >> outMat[i])) return false;
        }
        return true;
    }

    double Determinant(int n, std::vector<double> a) {
        double det = 1.0;
        for (int i = 0; i < n; ++i) {
            int piv = i;
            for (int r = i + 1; r < n; ++r) {
                if (std::fabs(a[r * n + i]) > std::fabs(a[piv * n + i])) piv = r;
            }
            if (std::fabs(a[piv * n + i]) < 1e-12) return 0.0;
            if (piv != i) {
                for (int c = i; c < n; ++c) std::swap(a[i * n + c], a[piv * n + c]);
                det = -det;
            }
            double diag = a[i * n + i];
            det *= diag;
            for (int r = i + 1; r < n; ++r) {
                double factor = a[r * n + i] / diag;
                for (int c = i; c < n; ++c) a[r * n + c] -= factor * a[i * n + c];
            }
        }
        return det;
    }

    LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_LAB6_CALC_DET: {
            int n = 0;
            std::vector<double> mat;
            if (TryReadClipboardMatrix(hWnd, n, mat)) {
                g_n = n;
                g_det = Determinant(n, mat);
                g_hasDet = true;
                InvalidateRect(hWnd, nullptr, TRUE);
            }
            return 0;
        }
        case WM_LAB6_SHUTDOWN:
            DestroyWindow(hWnd);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hWnd, &ps);
            const wchar_t* title = L"Object3: Детермінант матриці";
            TextOutW(hdc, 12, 12, title, lstrlenW(title));
            if (g_hasDet) {
                std::wstring s = L"n = " + std::to_wstring(g_n) + L", det = " + std::to_wstring(std::llround(g_det));
                TextOutW(hdc, 12, 48, s.c_str(), static_cast<int>(s.size()));
            }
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
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassObject3;
    RegisterClassExW(&wc);

    HWND hWnd = CreateWindowExW(0, kClassObject3, L"Object3 — Детермінант",
        WS_OVERLAPPEDWINDOW, 580, 100, 360, 180,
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