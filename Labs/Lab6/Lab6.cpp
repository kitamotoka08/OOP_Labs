#include <windows.h>
#include <string>
#include "Lab6Protocol.h"

namespace {
    constexpr int IDM_RUN_TASK = 7001;

    struct DialogParams {
        int n = 3;
        int minVal = -5;
        int maxVal = 5;
        bool ok = false;
    };

    HWND EnsureProcessWindow(const wchar_t* className, const wchar_t* exeName, int x, int y, int w, int h) {
        HWND hWnd = FindWindowW(className, nullptr);
        if (!hWnd) {
            wchar_t dir[MAX_PATH]{};
            GetModuleFileNameW(nullptr, dir, MAX_PATH);
            wchar_t* slash = wcsrchr(dir, L'\\');
            if (slash) *(slash + 1) = L'\0';
            std::wstring fullPath = std::wstring(dir) + exeName;

            STARTUPINFOW si{ sizeof(si) };
            PROCESS_INFORMATION pi{};
            std::wstring cmd = L"\"" + fullPath + L"\"";
            if (CreateProcessW(fullPath.c_str(), cmd.data(), nullptr, nullptr,
                FALSE, 0, nullptr, nullptr, &si, &pi)) {
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
                for (int i = 0; i < 40 && !hWnd; ++i) {
                    Sleep(50);
                    hWnd = FindWindowW(className, nullptr);
                }
            }
        }
        if (hWnd) {
            ShowWindow(hWnd, SW_SHOW);
            SetWindowPos(hWnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return hWnd;
    }

    bool ShowParamDialog(HWND hParent, DialogParams& cfg) {
        WNDCLASSEXW dwc{ sizeof(dwc) };
        dwc.lpfnWndProc = [](HWND h, UINT m, WPARAM w, LPARAM l) -> LRESULT {
            auto* p = reinterpret_cast<DialogParams*>(GetWindowLongPtrW(h, GWLP_USERDATA));
            if (m == WM_CREATE) {
                auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
                p = static_cast<DialogParams*>(cs->lpCreateParams);
                SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(p));
                CreateWindowW(L"STATIC", L"n (1..10):", WS_CHILD | WS_VISIBLE, 12, 14, 80, 20, h, nullptr, nullptr, nullptr);
                CreateWindowW(L"EDIT", std::to_wstring(p->n).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 100, 12, 80, 22, h, (HMENU)101, nullptr, nullptr);
                CreateWindowW(L"STATIC", L"Min:", WS_CHILD | WS_VISIBLE, 12, 44, 80, 20, h, nullptr, nullptr, nullptr);
                CreateWindowW(L"EDIT", std::to_wstring(p->minVal).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER, 100, 42, 80, 22, h, (HMENU)102, nullptr, nullptr);
                CreateWindowW(L"STATIC", L"Max:", WS_CHILD | WS_VISIBLE, 12, 74, 80, 20, h, nullptr, nullptr, nullptr);
                CreateWindowW(L"EDIT", std::to_wstring(p->maxVal).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER, 100, 72, 80, 22, h, (HMENU)103, nullptr, nullptr);
                CreateWindowW(L"BUTTON", L"Виконати", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 30, 112, 90, 28, h, (HMENU)IDOK, nullptr, nullptr);
                CreateWindowW(L"BUTTON", L"Скасувати", WS_CHILD | WS_VISIBLE, 130, 112, 90, 28, h, (HMENU)IDCANCEL, nullptr, nullptr);
                return 0;
            }
            if (m == WM_COMMAND && p) {
                if (LOWORD(w) == IDOK) {
                    wchar_t b1[32], b2[32], b3[32];
                    GetDlgItemTextW(h, 101, b1, 32);
                    GetDlgItemTextW(h, 102, b2, 32);
                    GetDlgItemTextW(h, 103, b3, 32);
                    p->n = _wtoi(b1);
                    p->minVal = _wtoi(b2);
                    p->maxVal = _wtoi(b3);
                    p->ok = (p->n >= 1 && p->n <= 10);
                    DestroyWindow(h);
                    return 0;
                }
                if (LOWORD(w) == IDCANCEL) {
                    p->ok = false;
                    DestroyWindow(h);
                    return 0;
                }
            }
            return DefWindowProcW(h, m, w, l);
            };
        dwc.hInstance = GetModuleHandleW(nullptr);
        dwc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW);
        dwc.lpszClassName = L"Lab6ParamDialogClass";
        RegisterClassExW(&dwc);

        EnableWindow(hParent, FALSE);
        HWND hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME, dwc.lpszClassName, L"Параметри матриці",
            WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
            300, 220, 260, 195, hParent, nullptr, dwc.hInstance, &cfg);
        MSG m{};
        while (IsWindow(hDlg) && GetMessageW(&m, nullptr, 0, 0)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
        return cfg.ok;
    }

    void RunWorkflow(HWND hWnd) {
        static DialogParams cfg{ 3, -5, 5, false };
        if (!ShowParamDialog(hWnd, cfg)) return;

        RECT work{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        int w = (work.right - work.left) / 2;
        int h = (work.bottom - work.top) / 2;

        SetWindowPos(hWnd, nullptr, work.left, work.top, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
        HWND hObj3 = EnsureProcessWindow(kClassObject3, L"Object3.exe", work.left, work.top + h, w * 2, h);
        HWND hObj2 = EnsureProcessWindow(kClassObject2, L"Object2.exe", work.left + w, work.top, w, h);

        if (hObj2) {
            Lab6Params params{ cfg.n, cfg.minVal, cfg.maxVal };
            COPYDATASTRUCT cds{};
            cds.dwData = COPYDATA_PARAMS;
            cds.cbData = sizeof(params);
            cds.lpData = &params;
            SendMessageW(hObj2, WM_COPYDATA, reinterpret_cast<WPARAM>(hWnd), reinterpret_cast<LPARAM>(&cds));
        }
        (void)hObj3;
    }

    LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_CREATE: {
            HMENU hBar = CreateMenu();
            HMENU hTask = CreatePopupMenu();
            AppendMenuW(hTask, MF_STRING, IDM_RUN_TASK, L"Виконати (варіант 1)");
            AppendMenuW(hBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hTask), L"Завдання");
            SetMenu(hWnd, hBar);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDM_RUN_TASK) {
                RunWorkflow(hWnd);
                return 0;
            }
            break;
        case WM_DESTROY: {
            if (HWND h2 = FindWindowW(kClassObject2, nullptr)) PostMessageW(h2, WM_LAB6_SHUTDOWN, 0, 0);
            if (HWND h3 = FindWindowW(kClassObject3, nullptr)) PostMessageW(h3, WM_LAB6_SHUTDOWN, 0, 0);
            PostQuitMessage(0);
            return 0;
        }
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassLab6;
    RegisterClassExW(&wc);

    HWND hWnd = CreateWindowExW(0, kClassLab6, L"Lab6 — Менеджер (Варіант 1)",
        WS_OVERLAPPEDWINDOW, 100, 100, 500, 300,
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