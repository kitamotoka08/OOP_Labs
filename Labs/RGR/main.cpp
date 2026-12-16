#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <algorithm>
#include <windows.h>
#include <string>
#include <vector>
#include <cwchar>
#include "ToolWin.h"

namespace {
    constexpr UINT IDM_TOOLS_SHOW_TOOLWIN = 1001;
    constexpr UINT IDM_TOOLS_CONFIG_2X7 = 1002;
    constexpr UINT IDM_TOOLS_CONFIG_1X14 = 1003;
    constexpr UINT IDM_TOOLS_CONFIG_14X1 = 1004;
    constexpr UINT IDM_FILE_EXIT = 1005;

    struct Stroke {
        int mode = 0;
        std::vector<POINT> points;
    };

    enum DrawMode {
        MODE_SELECT = 0,
        MODE_LINE = 1,
        MODE_RECT = 2,
        MODE_ELLIPSE = 3,
        MODE_FREEHAND = 4
    };
}

class AppToolWin : public MyToolWinClass {
public:
    void SetStatusCallback(void (*cb)(HWND, const std::wstring&, int, bool), HWND hMain) {
        m_cb = cb;
        m_hMain = hMain;
    }

protected:
    void OnToolButtonClick(int buttonIndex, bool isChecked) override {
        std::wstring msg = L"Натиснуто кнопку #" + std::to_wstring(buttonIndex + 1);
        if (m_cb && m_hMain) {
            m_cb(m_hMain, msg, buttonIndex, isChecked);
        }
    }

private:
    void (*m_cb)(HWND, const std::wstring&, int, bool) = nullptr;
    HWND m_hMain = nullptr;
};

namespace {
    HWND g_hMainWnd = nullptr;
    AppToolWin g_toolWin;
    std::wstring g_statusText = L"Оберіть режим у вікні ToolWin або відкрийте його через меню «Засоби».";
    int g_activeMode = MODE_SELECT;
    bool g_drawing = false;
    std::vector<Stroke> g_strokes;

    const wchar_t* kTooltips[14] = {
        L"Вибір об'єкта",
        L"Малювання лінії (фіксація режиму)",
        L"Малювання прямокутника (фіксація режиму)",
        L"Малювання еліпса (фіксація режиму)",
        L"Вільне малювання пером (фіксація режиму)",
        L"Збільшити масштаб",
        L"Зменшити масштаб",
        L"Панорамування",
        L"Прив'язка до сітки",
        L"Заливка кольором",
        L"Товщина лінії",
        L"Очистити полотно",
        L"Скасувати останній елемент",
        L"Властивості елемента"
    };



    std::vector<HBITMAP> CreateDemoBitmaps(HDC refDC, int size) {
        std::vector<HBITMAP> list;
        list.reserve(14);

        const int pad = (std::max)(3, size / 6);

        for (int i = 0; i < 14; ++i) {
            HBITMAP hBmp = CreateCompatibleBitmap(refDC, size, size);
            HDC hMem = CreateCompatibleDC(refDC);
            HGDIOBJ hOldBmp = SelectObject(hMem, hBmp);

            RECT r{ 0, 0, size, size };
            HBRUSH hBg = CreateSolidBrush(RGB(248, 250, 252));
            FillRect(hMem, &r, hBg);
            DeleteObject(hBg);

            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(30, 41, 59));
            HGDIOBJ hOldPen = SelectObject(hMem, hPen);
            HGDIOBJ hOldBrush = SelectObject(hMem, GetStockObject(NULL_BRUSH));

            const int x0 = pad;
            const int y0 = pad;
            const int x1 = size - pad;
            const int y1 = size - pad;
            const int cx = size / 2;
            const int cy = size / 2;

            switch (i) {
            case 0: {
                POINT tri[3]{
                    { x0 + 2, y0 },
                    { x0 + 2, y1 - 1 },
                    { x1 - 2, cy + 2 }
                };
                HBRUSH hFill = CreateSolidBrush(RGB(37, 99, 235));
                SelectObject(hMem, hFill);
                Polygon(hMem, tri, 3);
                DeleteObject(hFill);
                break;
            }
            case 1: {
                HPEN hLinePen = CreatePen(PS_SOLID, 2, RGB(220, 38, 38));
                SelectObject(hMem, hLinePen);
                MoveToEx(hMem, x0, y1, nullptr);
                LineTo(hMem, x1, y0);
                SelectObject(hMem, hOldPen);
                DeleteObject(hLinePen);
                break;
            }
            case 2: {
                HBRUSH hFill = CreateSolidBrush(RGB(187, 247, 208));
                SelectObject(hMem, hFill);
                Rectangle(hMem, x0, y0 + 2, x1, y1 - 2);
                DeleteObject(hFill);
                break;
            }
            case 3: {
                HBRUSH hFill = CreateSolidBrush(RGB(254, 240, 138));
                SelectObject(hMem, hFill);
                Ellipse(hMem, x0, y0, x1, y1);
                DeleteObject(hFill);
                break;
            }
            case 4: {
                HPEN hWave = CreatePen(PS_SOLID, 2, RGB(124, 58, 237));
                SelectObject(hMem, hWave);
                POINT pts[5]{
                    { x0, cy + 3 },
                    { x0 + (x1 - x0) / 4, y0 },
                    { cx, cy },
                    { x0 + 3 * (x1 - x0) / 4, y1 },
                    { x1, cy - 3 }
                };
                Polyline(hMem, pts, 5);
                SelectObject(hMem, hOldPen);
                DeleteObject(hWave);
                break;
            }
            case 5: {
                Ellipse(hMem, x0, y0, x1 - 3, y1 - 3);
                MoveToEx(hMem, x1 - 4, y1 - 4, nullptr);
                LineTo(hMem, x1 + 1, y1 + 1);
                const int lx = (x0 + x1 - 3) / 2;
                const int ly = (y0 + y1 - 3) / 2;
                MoveToEx(hMem, lx - 3, ly, nullptr); LineTo(hMem, lx + 4, ly);
                MoveToEx(hMem, lx, ly - 3, nullptr); LineTo(hMem, lx, ly + 4);
                break;
            }
            case 6: {
                Ellipse(hMem, x0, y0, x1 - 3, y1 - 3);
                MoveToEx(hMem, x1 - 4, y1 - 4, nullptr);
                LineTo(hMem, x1 + 1, y1 + 1);
                const int lx = (x0 + x1 - 3) / 2;
                const int ly = (y0 + y1 - 3) / 2;
                MoveToEx(hMem, lx - 3, ly, nullptr); LineTo(hMem, lx + 4, ly);
                break;
            }
            case 7: {
                MoveToEx(hMem, cx, y0, nullptr); LineTo(hMem, cx, y1);
                MoveToEx(hMem, x0, cy, nullptr); LineTo(hMem, x1, cy);
                break;
            }
            case 8: {
                for (int g = 0; g <= 2; ++g) {
                    int gx = x0 + g * (x1 - x0) / 2;
                    int gy = y0 + g * (y1 - y0) / 2;
                    MoveToEx(hMem, gx, y0, nullptr); LineTo(hMem, gx, y1);
                    MoveToEx(hMem, x0, gy, nullptr); LineTo(hMem, x1, gy);
                }
                break;
            }
            case 9: {
                HBRUSH hDrop = CreateSolidBrush(RGB(14, 165, 233));
                SelectObject(hMem, hDrop);
                Ellipse(hMem, x0 + 3, cy - 2, x1 - 3, y1);
                MoveToEx(hMem, cx, y0, nullptr);
                LineTo(hMem, x0 + 3, cy);
                LineTo(hMem, x1 - 3, cy);
                LineTo(hMem, cx, y0);
                DeleteObject(hDrop);
                break;
            }
            case 10: {
                HPEN p1 = CreatePen(PS_SOLID, 1, RGB(30, 41, 59));
                HPEN p2 = CreatePen(PS_SOLID, 2, RGB(30, 41, 59));
                HPEN p3 = CreatePen(PS_SOLID, 3, RGB(30, 41, 59));
                SelectObject(hMem, p1); MoveToEx(hMem, x0, y0 + 2, nullptr); LineTo(hMem, x1, y0 + 2);
                SelectObject(hMem, p2); MoveToEx(hMem, x0, cy, nullptr); LineTo(hMem, x1, cy);
                SelectObject(hMem, p3); MoveToEx(hMem, x0, y1 - 2, nullptr); LineTo(hMem, x1, y1 - 2);
                SelectObject(hMem, hOldPen);
                DeleteObject(p1); DeleteObject(p2); DeleteObject(p3);
                break;
            }
            case 11: {
                HPEN hDel = CreatePen(PS_SOLID, 2, RGB(220, 38, 38));
                SelectObject(hMem, hDel);
                MoveToEx(hMem, x0 + 1, y0 + 1, nullptr); LineTo(hMem, x1, y1);
                MoveToEx(hMem, x1, y0 + 1, nullptr); LineTo(hMem, x0 + 1, y1);
                SelectObject(hMem, hOldPen);
                DeleteObject(hDel);
                break;
            }
            case 12: {
                MoveToEx(hMem, x1, y0 + 2, nullptr);
                LineTo(hMem, x0 + 3, y0 + 2);
                LineTo(hMem, x0 + 3, y1 - 2);
                LineTo(hMem, x1 - 2, y1 - 2);
                MoveToEx(hMem, x0 + 3, y0 + 2, nullptr); LineTo(hMem, x0 + 7, y0 - 2);
                MoveToEx(hMem, x0 + 3, y0 + 2, nullptr); LineTo(hMem, x0 + 7, y0 + 6);
                break;
            }
            default: {
                Rectangle(hMem, x0, y0, x1, y1);
                HBRUSH hDot = CreateSolidBrush(RGB(234, 88, 12));
                SelectObject(hMem, hDot);
                Ellipse(hMem, cx - 3, cy - 3, cx + 3, cy + 3);
                DeleteObject(hDot);
                break;
            }
            }

            SelectObject(hMem, hOldBrush);
            SelectObject(hMem, hOldPen);
            DeleteObject(hPen);
            SelectObject(hMem, hOldBmp);
            DeleteDC(hMem);
            list.push_back(hBmp);
        }

        return list;
    }

    void DestroyDemoBitmaps(std::vector<HBITMAP>& list) {
        for (HBITMAP h : list) {
            if (h) DeleteObject(h);
        }
        list.clear();
    }

    std::vector<HBITMAP> g_demoBitmaps;

    void ConfigureToolWin(HWND hParent, HINSTANCE hInst, int nx, int ny, int btnSize, const wchar_t* title) {
        g_toolWin.Destroy();
        if (!g_toolWin.Create(hParent, hInst, nx, ny, btnSize, title)) {
            return;
        }
        if (g_demoBitmaps.empty()) {
            HDC hdc = GetDC(hParent);
            g_demoBitmaps = CreateDemoBitmaps(hdc, btnSize);
            ReleaseDC(hParent, hdc);
        }
        g_toolWin.SetButtonBitmapHandles(g_demoBitmaps.data(), g_demoBitmaps.size());
        g_toolWin.SetButtonTooltips(kTooltips, 14);

        bool toggleFlags[14] = {
            false, true, true, true, true,
            false, false, false, false, false,
            false, false, false, false
        };
        g_toolWin.SetToggleableButtons(toggleFlags, 14);

        if (g_activeMode >= MODE_LINE && g_activeMode <= MODE_FREEHAND) {
            g_toolWin.SetButtonChecked(g_activeMode, true);
        }

        g_toolWin.Show(SW_SHOW);
    }

    void OnToolButtonCallback(HWND hMain, const std::wstring& info, int index, bool isChecked) {
        if (index >= 1 && index <= 4) {
            for (int k = 1; k <= 4; ++k) {
                if (k != index) {
                    g_toolWin.SetButtonChecked(k, false);
                }
            }
            g_activeMode = isChecked ? index : MODE_SELECT;
        }
        else if (index == 11) {
            g_strokes.clear();
        }
        else if (index == 12 && !g_strokes.empty()) {
            g_strokes.pop_back();
        }

        g_statusText = info + (isChecked ? L" [ФІКСОВАНО]" : L"");
        InvalidateRect(hMain, nullptr, TRUE);
    }

    HMENU BuildMainMenu() {
        HMENU hMenuBar = CreateMenu();
        HMENU hFile = CreatePopupMenu();
        AppendMenuW(hFile, MF_STRING, IDM_FILE_EXIT, L"Вихід");

        HMENU hTools = CreatePopupMenu();
        AppendMenuW(hTools, MF_STRING, IDM_TOOLS_SHOW_TOOLWIN, L"Показати вікно ToolWin");
        AppendMenuW(hTools, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hTools, MF_STRING, IDM_TOOLS_CONFIG_2X7, L"Конфігурація 2×7");
        AppendMenuW(hTools, MF_STRING, IDM_TOOLS_CONFIG_1X14, L"Конфігурація 1×14");
        AppendMenuW(hTools, MF_STRING, IDM_TOOLS_CONFIG_14X1, L"Конфігурація 14×1 (підказки в заголовку)");

        AppendMenuW(hMenuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), L"Файл");
        AppendMenuW(hMenuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hTools), L"Засоби");
        return hMenuBar;
    }

    LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        HINSTANCE hInst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hWnd, GWLP_HINSTANCE));

        switch (msg) {
        case WM_CREATE: {
            g_hMainWnd = hWnd;
            g_toolWin.SetStatusCallback(OnToolButtonCallback, hWnd);
            ConfigureToolWin(hWnd, hInst, 2, 7, 28, L"ToolWin (2×7)");
            return 0;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
            case IDM_FILE_EXIT:
                DestroyWindow(hWnd);
                return 0;
            case IDM_TOOLS_SHOW_TOOLWIN:
                if (!g_toolWin.GetHwnd()) {
                    ConfigureToolWin(hWnd, hInst, 2, 7, 28, L"ToolWin (2×7)");
                }
                else {
                    g_toolWin.Show(SW_SHOW);
                }
                return 0;
            case IDM_TOOLS_CONFIG_2X7:
                ConfigureToolWin(hWnd, hInst, 2, 7, 28, L"ToolWin (2×7)");
                return 0;
            case IDM_TOOLS_CONFIG_1X14:
                ConfigureToolWin(hWnd, hInst, 1, 14, 28, L"ToolWin (1×14)");
                return 0;
            case IDM_TOOLS_CONFIG_14X1:
                ConfigureToolWin(hWnd, hInst, 14, 1, 28, L"Інструменти");
                return 0;
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            if (g_activeMode >= MODE_LINE && g_activeMode <= MODE_FREEHAND) {
                g_drawing = true;
                SetCapture(hWnd);
                Stroke st{};
                st.mode = g_activeMode;
                POINT pt{ static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
                st.points.push_back(pt);
                st.points.push_back(pt);
                g_strokes.push_back(st);
                InvalidateRect(hWnd, nullptr, TRUE);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (g_drawing && !g_strokes.empty()) {
                POINT pt{ static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
                Stroke& st = g_strokes.back();
                if (st.mode == MODE_FREEHAND) {
                    st.points.push_back(pt);
                }
                else if (st.points.size() >= 2) {
                    st.points[1] = pt;
                }
                InvalidateRect(hWnd, nullptr, TRUE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (g_drawing) {
                g_drawing = false;
                if (GetCapture() == hWnd) {
                    ReleaseCapture();
                }
                InvalidateRect(hWnd, nullptr, TRUE);
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hWnd, &ps);
            RECT cr{};
            GetClientRect(hWnd, &cr);
            FillRect(hdc, &cr, reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1));

            for (const auto& st : g_strokes) {
                if (st.points.size() < 2) continue;
                if (st.mode == MODE_FREEHAND) {
                    Polyline(hdc, st.points.data(), static_cast<int>(st.points.size()));
                }
                else if (st.mode == MODE_LINE) {
                    MoveToEx(hdc, st.points[0].x, st.points[0].y, nullptr);
                    LineTo(hdc, st.points[1].x, st.points[1].y);
                }
                else if (st.mode == MODE_RECT) {
                    Rectangle(hdc, st.points[0].x, st.points[0].y, st.points[1].x, st.points[1].y);
                }
                else if (st.mode == MODE_ELLIPSE) {
                    Ellipse(hdc, st.points[0].x, st.points[0].y, st.points[1].x, st.points[1].y);
                }
            }

            SetBkMode(hdc, TRANSPARENT);
            RECT infoRect{ 12, 12, cr.right - 12, 60 };
            DrawTextW(hdc, g_statusText.c_str(), -1, &infoRect, DT_LEFT | DT_TOP | DT_WORDBREAK);

            EndPaint(hWnd, &ps);
            return 0;
        }
        case WM_DESTROY: {
            g_toolWin.Destroy();
            DestroyDemoBitmaps(g_demoBitmaps);
            PostQuitMessage(0);
            return 0;
        }
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    const wchar_t* kMainClass = L"MainProgramWindowClass";

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kMainClass;

    if (!RegisterClassExW(&wc)) {
        return 1;
    }

    HMENU hMenu = BuildMainMenu();
    HWND hMain = CreateWindowExW(
        0,
        kMainClass,
        L"Головне вікно програми — РГР ООП (Варіант 1: ToolWin)",
        WS_OVERLAPPEDWINDOW,
        320, 120, 760, 500,
        nullptr,
        hMenu,
        hInstance,
        nullptr
    );

    if (!hMain) {
        return 1;
    }

    ShowWindow(hMain, nCmdShow);
    UpdateWindow(hMain);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}
