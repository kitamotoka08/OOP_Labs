#include "Lab3Window.h"

namespace {
    const wchar_t* kClassName = L"Lab3MainWindowClass";

    const wchar_t* GetShapeTooltip(int cmdId) {
        switch (cmdId) {
        case IDM_L3_POINT:   return L"Крапка";
        case IDM_L3_LINE:    return L"Лінія";
        case IDM_L3_RECT:    return L"Прямокутник";
        case IDM_L3_ELLIPSE: return L"Еліпс";
        default:             return L"Об’єкт";
        }
    }

    HBITMAP CreateShapeIcon(HDC refDC, int index, int size) {
        HBITMAP hBmp = CreateCompatibleBitmap(refDC, size, size);
        HDC hMem = CreateCompatibleDC(refDC);
        HGDIOBJ hOldBmp = SelectObject(hMem, hBmp);

        RECT rc{ 0, 0, size, size };
        HBRUSH hBg = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
        FillRect(hMem, &rc, hBg);
        DeleteObject(hBg);

        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        HGDIOBJ hOldPen = SelectObject(hMem, hPen);
        HGDIOBJ hOldBrush = SelectObject(hMem, GetStockObject(NULL_BRUSH));

        int p = 3;
        switch (index) {
        case 0:
            SetPixel(hMem, size / 2, size / 2, RGB(0, 0, 0));
            SetPixel(hMem, size / 2 + 1, size / 2, RGB(0, 0, 0));
            SetPixel(hMem, size / 2, size / 2 + 1, RGB(0, 0, 0));
            SetPixel(hMem, size / 2 + 1, size / 2 + 1, RGB(0, 0, 0));
            break;
        case 1: 
            MoveToEx(hMem, p, size - p, nullptr);
            LineTo(hMem, size - p, p);
            break;
        case 2:
        {
            HBRUSH hBr = CreateSolidBrush(RGB(144, 238, 144));
            SelectObject(hMem, hBr);
            Rectangle(hMem, p, p + 2, size - p, size - p - 2);
            DeleteObject(hBr);
            break;
        }
        case 3:
        default:
        {
            HBRUSH hBr = CreateSolidBrush(RGB(255, 255, 255));
            SelectObject(hMem, hBr);
            Ellipse(hMem, p, p, size - p, size - p);
            DeleteObject(hBr);
            break;
        }
        }

        SelectObject(hMem, hOldBrush);
        SelectObject(hMem, hOldPen);
        DeleteObject(hPen);
        SelectObject(hMem, hOldBmp);
        DeleteDC(hMem);
        return hBmp;
    }
}

Lab3Window::Lab3Window() = default;

Lab3Window::~Lab3Window() {
    for (int i = 0; i < shapeCount; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    delete currentShape;
    currentShape = nullptr;

    if (m_hImgList) {
        ImageList_Destroy(m_hImgList);
        m_hImgList = nullptr;
    }
}

HMENU Lab3Window::CreateMenuBar() {
    HMENU hMenuBar = CreateMenu();

    HMENU hFile = CreatePopupMenu();

    HMENU hObjects = CreatePopupMenu();
    AppendMenuW(hObjects, MF_STRING, IDM_L3_POINT, L"Крапка");
    AppendMenuW(hObjects, MF_STRING, IDM_L3_LINE, L"Лінія");
    AppendMenuW(hObjects, MF_STRING, IDM_L3_RECT, L"Прямокутник");
    AppendMenuW(hObjects, MF_STRING, IDM_L3_ELLIPSE, L"Еліпс");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuW(hHelp, MF_STRING, IDM_L3_ABOUT, L"Про програму");

    AppendMenuW(hMenuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), L"Файл");
    AppendMenuW(hMenuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hObjects), L"Об’єкти");
    AppendMenuW(hMenuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp), L"Довідка");

    return hMenuBar;
}

HIMAGELIST Lab3Window::CreateIconsImageList(HWND hWnd) {
    constexpr int kSize = 16;
    constexpr int kCount = 4;
    HIMAGELIST hList = ImageList_Create(kSize, kSize, ILC_COLOR24, kCount, 1);
    if (!hList) return nullptr;

    HDC hdc = GetDC(hWnd);
    for (int i = 0; i < kCount; ++i) {
        HBITMAP hBmp = CreateShapeIcon(hdc, i, kSize);
        ImageList_Add(hList, hBmp, nullptr);
        DeleteObject(hBmp);
    }
    ReleaseDC(hWnd, hdc);
    return hList;
}

void Lab3Window::CreateToolBar(HWND hWnd) {
    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);

    m_hToolBar = CreateWindowExW(
        0,
        TOOLBARCLASSNAMEW,
        nullptr,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS,
        0, 0, 0, 0,
        hWnd,
        reinterpret_cast<HMENU>(4001),
        m_hInst,
        nullptr
    );
    if (!m_hToolBar) return;

    SendMessageW(m_hToolBar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    m_hImgList = CreateIconsImageList(hWnd);
    if (m_hImgList) {
        SendMessageW(m_hToolBar, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(m_hImgList));
    }

    const int ids[4] = { IDM_L3_POINT, IDM_L3_LINE, IDM_L3_RECT, IDM_L3_ELLIPSE };
    TBBUTTON buttons[4]{};
    for (int i = 0; i < 4; ++i) {
        buttons[i].iBitmap = i;
        buttons[i].idCommand = ids[i];
        buttons[i].fsState = TBSTATE_ENABLED;
        buttons[i].fsStyle = TBSTYLE_CHECKGROUP;
        buttons[i].dwData = 0;
        buttons[i].iString = 0;
    }

    SendMessageW(m_hToolBar, TB_ADDBUTTONS, 4, reinterpret_cast<LPARAM>(buttons));
    SendMessageW(m_hToolBar, TB_AUTOSIZE, 0, 0);
}

void Lab3Window::SetShapeMode(int mode, UINT cmdId, const wchar_t* uaName) {
    currentMode = mode;
    if (m_hToolBar) {
        SendMessageW(m_hToolBar, TB_CHECKBUTTON, cmdId, MAKELPARAM(TRUE, 0));
    }
    wchar_t title[128]{};
    wsprintfW(title, L"Lab3 - Об’єкт : %s", uaName);
    SetWindowTextW(m_hWnd, title);
}

bool Lab3Window::Create(HINSTANCE hInstance, int nCmdShow) {
    m_hInst = hInstance;

    WNDCLASSEXW wcex{};
    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = Lab3Window::StaticWndProc;
    wcex.hInstance = m_hInst;
    wcex.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcex.lpszClassName = kClassName;

    if (!RegisterClassExW(&wcex)) {
        return false;
    }

    HMENU hMenu = CreateMenuBar();
    m_hWnd = CreateWindowExW(
        0,
        kClassName,
        L"Lab3",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0,
        nullptr,
        hMenu,
        m_hInst,
        this
    );

    if (!m_hWnd) {
        return false;
    }

    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);
    return true;
}

int Lab3Window::Run() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK Lab3Window::StaticWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    Lab3Window* self = nullptr;
    if (message == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Lab3Window*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hWnd;
    }
    else {
        self = reinterpret_cast<Lab3Window*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }

    if (!self) {
        return DefWindowProcW(hWnd, message, wParam, lParam);
    }

    switch (message) {
    case WM_CREATE:      return self->OnCreate(hWnd);
    case WM_SIZE:        return self->OnSize(hWnd, lParam);
    case WM_COMMAND:     return self->OnCommand(hWnd, wParam);
    case WM_NOTIFY:      return self->OnNotify(hWnd, wParam, lParam);
    case WM_LBUTTONDOWN: return self->OnLButtonDown(hWnd, lParam);
    case WM_MOUSEMOVE:   return self->OnMouseMove(hWnd, lParam);
    case WM_LBUTTONUP:   return self->OnLButtonUp(hWnd, lParam);
    case WM_PAINT:       return self->OnPaint(hWnd);
    case WM_DESTROY:     return self->OnDestroy(hWnd);
    default:             return DefWindowProcW(hWnd, message, wParam, lParam);
    }
}

LRESULT Lab3Window::OnCreate(HWND hWnd) {
    CreateToolBar(hWnd);
    return 0;
}

LRESULT Lab3Window::OnSize(HWND, LPARAM) {
    if (m_hToolBar) {
        SendMessageW(m_hToolBar, TB_AUTOSIZE, 0, 0);
    }
    return 0;
}

LRESULT Lab3Window::OnCommand(HWND hWnd, WPARAM wParam) {
    switch (LOWORD(wParam)) {
    case IDM_L3_POINT:
        SetShapeMode(0, IDM_L3_POINT, L"Крапка");
        break;
    case IDM_L3_LINE:
        SetShapeMode(1, IDM_L3_LINE, L"Лінія");
        break;
    case IDM_L3_RECT:
        SetShapeMode(2, IDM_L3_RECT, L"Прямокутник");
        break;
    case IDM_L3_ELLIPSE:
        SetShapeMode(3, IDM_L3_ELLIPSE, L"Еліпс");
        break;
    case IDM_L3_ABOUT:
        MessageBoxW(hWnd, L"Лабораторна робота №3 (Варіант 1)", L"Довідка", MB_OK | MB_ICONINFORMATION);
        break;
    case IDM_L3_EXIT:
        DestroyWindow(hWnd);
        break;
    default:
        return DefWindowProcW(hWnd, WM_COMMAND, wParam, 0);
    }
    return 0;
}

LRESULT Lab3Window::OnNotify(HWND, WPARAM, LPARAM lParam) {
    auto* nmhdr = reinterpret_cast<NMHDR*>(lParam);
    if (!nmhdr) return 0;

    if (nmhdr->code == TTN_GETDISPINFO) {
        auto* ttdi = reinterpret_cast<NMTTDISPINFOW*>(lParam);
        ttdi->lpszText = const_cast<LPWSTR>(GetShapeTooltip(static_cast<int>(nmhdr->idFrom)));
        return 0;
    }
    return 0;
}

LRESULT Lab3Window::OnLButtonDown(HWND hWnd, LPARAM lParam) {
    if (shapeCount < MAX_SHAPES_LAB3) {
        x1 = LOWORD(lParam);
        y1 = HIWORD(lParam);
        x2 = x1;
        y2 = y1;
        isDrawing = true;

        switch (currentMode) {
        case 0: currentShape = new PointShape(); break;
        case 1: currentShape = new LineShape(); break;
        case 2: currentShape = new RectShape(); break;
        case 3: currentShape = new EllipseShape(); break;
        }
        if (currentShape) {
            currentShape->Set(x1, y1, x2, y2);
        }
        SetCapture(hWnd);
    }
    return 0;
}

LRESULT Lab3Window::OnMouseMove(HWND hWnd, LPARAM lParam) {
    if (isDrawing && currentShape != nullptr) {
        HDC hdc = GetDC(hWnd);
        SetROP2(hdc, R2_NOTXORPEN);
        HPEN hPenRubber = CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPenRubber);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

        currentShape->DrawRubber(hdc);

        x2 = LOWORD(lParam);
        y2 = HIWORD(lParam);
        currentShape->Set(x1, y1, x2, y2);

        currentShape->DrawRubber(hdc);

        SelectObject(hdc, hOldPen);
        SelectObject(hdc, hOldBrush);
        DeleteObject(hPenRubber);
        ReleaseDC(hWnd, hdc);
    }
    return 0;
}

LRESULT Lab3Window::OnLButtonUp(HWND, LPARAM lParam) {
    if (isDrawing && currentShape != nullptr) {
        isDrawing = false;
        if (GetCapture() == m_hWnd) {
            ReleaseCapture();
        }

        x2 = LOWORD(lParam);
        y2 = HIWORD(lParam);
        currentShape->Set(x1, y1, x2, y2);
        pcshape[shapeCount] = currentShape;
        shapeCount++;

        currentShape = nullptr;
        InvalidateRect(m_hWnd, nullptr, TRUE);
    }
    return 0;
}

LRESULT Lab3Window::OnPaint(HWND hWnd) {
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(hWnd, &ps);

    for (int i = 0; i < shapeCount; ++i) {
        if (pcshape[i]) {
            pcshape[i]->Draw(hdc);
        }
    }

    EndPaint(hWnd, &ps);
    return 0;
}

LRESULT Lab3Window::OnDestroy(HWND) {
    for (int i = 0; i < shapeCount; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount = 0;
    PostQuitMessage(0);
    return 0;
}   