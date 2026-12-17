#include "MyEditor.h"

namespace {
    constexpr const wchar_t* kEditorClass = L"Lab4MyEditorWindowClass";

    const wchar_t* GetToolTip(int cmdId) {
        switch (cmdId) {
        case IDM_L4_POINT:        return L"Крапка";
        case IDM_L4_LINE:         return L"Лінія";
        case IDM_L4_RECT:         return L"Прямокутник";
        case IDM_L4_ELLIPSE:      return L"Еліпс";
        case IDM_L4_LINE_CIRCLES: return L"Лінія з кружечками";
        case IDM_L4_CUBE_WIRE:    return L"Каркас кубу";
        default:                  return L"Об’єкт";
        }
    }

    HBITMAP MakeToolIcon(HDC refDC, int index, int size) {
        HBITMAP hBmp = CreateCompatibleBitmap(refDC, size, size);
        HDC hMem = CreateCompatibleDC(refDC);
        HBITMAP hOldBmp = (HBITMAP)::SelectObject(hMem, hBmp);

        RECT rc{ 0, 0, size, size };
        HBRUSH hBg = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
        FillRect(hMem, &rc, hBg);
        ::DeleteObject(hBg);

        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        HPEN hOldPen = (HPEN)::SelectObject(hMem, hPen);
        HBRUSH hOldBrush = (HBRUSH)::SelectObject(hMem, (HBRUSH)GetStockObject(NULL_BRUSH));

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
            HBRUSH hPrevBr = (HBRUSH)::SelectObject(hMem, hBr);
            Rectangle(hMem, p, p + 2, size - p, size - p - 2);
            ::SelectObject(hMem, hPrevBr);
            ::DeleteObject(hBr);
            break;
        }
        case 3:
        {
            HBRUSH hBr = (HBRUSH)GetStockObject(WHITE_BRUSH);
            HBRUSH hPrevBr = (HBRUSH)::SelectObject(hMem, hBr);
            Ellipse(hMem, p, p, size - p, size - p);
            ::SelectObject(hMem, hPrevBr);
            break;
        }
        case 4:
            MoveToEx(hMem, p + 2, size - p - 2, nullptr);
            LineTo(hMem, size - p - 2, p + 2);
            Ellipse(hMem, p - 1, size - p - 5, p + 5, size - p + 1);
            Ellipse(hMem, size - p - 5, p - 1, size - p + 1, p + 5);
            break;
        case 5:
        default:
            Rectangle(hMem, p, p + 3, size - p - 3, size - p);
            Rectangle(hMem, p + 3, p, size - p, size - p - 3);
            break;
        }

        ::SelectObject(hMem, hOldBrush);
        ::SelectObject(hMem, hOldPen);
        ::DeleteObject(hPen);
        ::SelectObject(hMem, hOldBmp);
        DeleteDC(hMem);
        return hBmp;
    }
}

MyEditor::MyEditor() = default;

MyEditor::~MyEditor() {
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

Shape* MyEditor::CreateShapeByMode(int mode) const {
    switch (mode) {
    case 0: return new PointShape();
    case 1: return new LineShape();
    case 2: return new RectShape();
    case 3: return new EllipseShape();
    case 4: return new LineWithCirclesShape();
    case 5: return new CubeWireframeShape();
    default: return nullptr;
    }
}

HMENU MyEditor::BuildMenu() {
    HMENU hBar = CreateMenu();

    HMENU hFile = CreatePopupMenu();

    HMENU hObjects = CreatePopupMenu();
    AppendMenuW(hObjects, MF_STRING, IDM_L4_POINT, L"Крапка");
    AppendMenuW(hObjects, MF_STRING, IDM_L4_LINE, L"Лінія");
    AppendMenuW(hObjects, MF_STRING, IDM_L4_RECT, L"Прямокутник");
    AppendMenuW(hObjects, MF_STRING, IDM_L4_ELLIPSE, L"Еліпс");
    AppendMenuW(hObjects, MF_STRING, IDM_L4_LINE_CIRCLES, L"Лінія з кружечками");
    AppendMenuW(hObjects, MF_STRING, IDM_L4_CUBE_WIRE, L"Каркас кубу");

    HMENU hHelp = CreatePopupMenu();
    AppendMenuW(hHelp, MF_STRING, IDM_L4_ABOUT, L"Про програму");

    AppendMenuW(hBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hFile), L"Файл");
    AppendMenuW(hBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hObjects), L"Об’єкти");
    AppendMenuW(hBar, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelp), L"Довідка");
    return hBar;
}

HIMAGELIST MyEditor::BuildIconsList(HWND hWnd) {
    constexpr int kSize = 16;
    constexpr int kCount = 6;
    HIMAGELIST hList = ImageList_Create(kSize, kSize, ILC_COLOR24, kCount, 1);
    if (!hList) return nullptr;

    HDC hdc = GetDC(hWnd);
    for (int i = 0; i < kCount; ++i) {
        HBITMAP hBmp = MakeToolIcon(hdc, i, kSize);
        ImageList_Add(hList, hBmp, nullptr);
        DeleteObject(hBmp);
    }
    ReleaseDC(hWnd, hdc);
    return hList;
}

void MyEditor::BuildToolBar(HWND hWnd) {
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
        reinterpret_cast<HMENU>(5001),
        m_hInst,
        nullptr
    );
    if (!m_hToolBar) return;

    SendMessageW(m_hToolBar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    m_hImgList = BuildIconsList(hWnd);
    if (m_hImgList) {
        SendMessageW(m_hToolBar, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(m_hImgList));
    }

    const int ids[6] = {
        IDM_L4_POINT,
        IDM_L4_LINE,
        IDM_L4_RECT,
        IDM_L4_ELLIPSE,
        IDM_L4_LINE_CIRCLES,
        IDM_L4_CUBE_WIRE
    };

    TBBUTTON btns[6]{};
    for (int i = 0; i < 6; ++i) {
        btns[i].iBitmap = i;
        btns[i].idCommand = ids[i];
        btns[i].fsState = TBSTATE_ENABLED;
        btns[i].fsStyle = TBSTYLE_CHECKGROUP;
        btns[i].dwData = 0;
        btns[i].iString = 0;
    }

    SendMessageW(m_hToolBar, TB_ADDBUTTONS, 6, reinterpret_cast<LPARAM>(btns));
    SendMessageW(m_hToolBar, TB_AUTOSIZE, 0, 0);
}

void MyEditor::SelectTool(int mode, UINT cmdId, const wchar_t* uaName) {
    currentMode = mode;
    if (m_hToolBar) {
        SendMessageW(m_hToolBar, TB_CHECKBUTTON, cmdId, MAKELPARAM(TRUE, 0));
    }
    wchar_t title[128]{};
    wsprintfW(title, L"Lab4 (Варіант 1) - Об’єкт : %s", uaName);
    SetWindowTextW(m_hWnd, title);
}

bool MyEditor::Init(HINSTANCE hInstance, int nCmdShow) {
    m_hInst = hInstance;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MyEditor::WndProc;
    wc.hInstance = m_hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kEditorClass;

    if (!RegisterClassExW(&wc)) {
        return false;
    }

    HMENU hMenu = BuildMenu();
    m_hWnd = CreateWindowExW(
        0,
        kEditorClass,
        L"Lab4 (Варіант 1)",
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

int MyEditor::Run() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK MyEditor::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MyEditor* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MyEditor*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hWnd;
    }
    else {
        self = reinterpret_cast<MyEditor*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }

    if (!self) {
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }

    switch (msg) {
    case WM_CREATE:      return self->OnCreate(hWnd);
    case WM_SIZE:        return self->OnSize(hWnd, lParam);
    case WM_COMMAND:     return self->OnCommand(hWnd, wParam);
    case WM_NOTIFY:      return self->OnNotify(hWnd, wParam, lParam);
    case WM_LBUTTONDOWN: return self->OnLButtonDown(hWnd, lParam);
    case WM_MOUSEMOVE:   return self->OnMouseMove(hWnd, lParam);
    case WM_LBUTTONUP:   return self->OnLButtonUp(hWnd, lParam);
    case WM_PAINT:       return self->OnPaint(hWnd);
    case WM_DESTROY:     return self->OnDestroy(hWnd);
    default:             return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}

LRESULT MyEditor::OnCreate(HWND hWnd) {
    BuildToolBar(hWnd);
    return 0;
}

LRESULT MyEditor::OnSize(HWND, LPARAM) {
    if (m_hToolBar) {
        SendMessageW(m_hToolBar, TB_AUTOSIZE, 0, 0);
    }
    return 0;
}

LRESULT MyEditor::OnCommand(HWND hWnd, WPARAM wParam) {
    switch (LOWORD(wParam)) {
    case IDM_L4_POINT:        SelectTool(0, IDM_L4_POINT, L"Крапка"); break;
    case IDM_L4_LINE:         SelectTool(1, IDM_L4_LINE, L"Лінія"); break;
    case IDM_L4_RECT:         SelectTool(2, IDM_L4_RECT, L"Прямокутник"); break;
    case IDM_L4_ELLIPSE:      SelectTool(3, IDM_L4_ELLIPSE, L"Еліпс"); break;
    case IDM_L4_LINE_CIRCLES: SelectTool(4, IDM_L4_LINE_CIRCLES, L"Лінія з кружечками"); break;
    case IDM_L4_CUBE_WIRE:    SelectTool(5, IDM_L4_CUBE_WIRE, L"Каркас кубу"); break;
    case IDM_L4_ABOUT:
        MessageBoxW(hWnd, L"Лабораторна робота №4 (Варіант 1)", L"Довідка", MB_OK | MB_ICONINFORMATION);
        break;
    default:
        return DefWindowProcW(hWnd, WM_COMMAND, wParam, 0);
    }
    return 0;
}

LRESULT MyEditor::OnNotify(HWND, WPARAM, LPARAM lParam) {
    auto* nmhdr = reinterpret_cast<NMHDR*>(lParam);
    if (!nmhdr) return 0;

    if (nmhdr->code == TTN_GETDISPINFO) {
        auto* ttdi = reinterpret_cast<NMTTDISPINFOW*>(lParam);
        ttdi->lpszText = const_cast<LPWSTR>(GetToolTip(static_cast<int>(nmhdr->idFrom)));
        return 0;
    }
    return 0;
}

LRESULT MyEditor::OnLButtonDown(HWND hWnd, LPARAM lParam) {
    if (shapeCount < MAX_SHAPES_LAB4) {
        x1 = LOWORD(lParam);
        y1 = HIWORD(lParam);
        x2 = x1;
        y2 = y1;
        isDrawing = true;

        currentShape = CreateShapeByMode(currentMode);
        if (currentShape) {
            currentShape->Set(x1, y1, x2, y2);
        }
        SetCapture(hWnd);
    }
    return 0;
}

LRESULT MyEditor::OnMouseMove(HWND hWnd, LPARAM lParam) {
    if (isDrawing && currentShape != nullptr) {
        HDC hdc = GetDC(hWnd);
        SetROP2(hdc, R2_NOTXORPEN);

        HPEN hPenRubber = CreatePen(PS_DOT, 1, RGB(0, 0, 0));
        HPEN hOldPen = (HPEN)::SelectObject(hdc, hPenRubber);
        HBRUSH hOldBrush = (HBRUSH)::SelectObject(hdc, (HBRUSH)GetStockObject(NULL_BRUSH));

        currentShape->DrawRubber(hdc);

        x2 = LOWORD(lParam);
        y2 = HIWORD(lParam);
        currentShape->Set(x1, y1, x2, y2);

        currentShape->DrawRubber(hdc);

        ::SelectObject(hdc, hOldBrush);
        ::SelectObject(hdc, hOldPen);
        ::DeleteObject(hPenRubber);
        ReleaseDC(hWnd, hdc);
    }
    return 0;
}

LRESULT MyEditor::OnLButtonUp(HWND, LPARAM lParam) {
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

LRESULT MyEditor::OnPaint(HWND hWnd) {
    PAINTSTRUCT ps{};
    HDC hdc = BeginPaint(hWnd, &ps);

    for (int i = 0; i < shapeCount; ++i) {
        if (pcshape[i]) {
            pcshape[i]->Show(hdc);
        }
    }

    EndPaint(hWnd, &ps);
    return 0;
}

LRESULT MyEditor::OnDestroy(HWND) {
    for (int i = 0; i < shapeCount; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount = 0;
    PostQuitMessage(0);
    return 0;
}