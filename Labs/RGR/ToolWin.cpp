#include "ToolWin.h"
#include <algorithm>
#include <cwchar>

MyToolWinClass::MyToolWinClass() = default;

MyToolWinClass::~MyToolWinClass() {
    ReleaseOwnedBitmaps();
    Destroy();
}

void MyToolWinClass::RegisterWindowClass() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    if (GetClassInfoExW(m_hInstance, kClassName, &wc)) {
        return;
    }

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MyToolWinClass::StaticWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = sizeof(LONG_PTR);
    wc.hInstance = m_hInstance;
    wc.hIcon = nullptr;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = kClassName;
    wc.hIconSm = nullptr;

    RegisterClassExW(&wc);
}

bool MyToolWinClass::Create(HWND hParent,
    HINSTANCE hInstance,
    int nx,
    int ny,
    int buttonsize,
    const wchar_t* baseTitle,
    int startX,
    int startY) {
    if (nx < 1) nx = 1;
    if (ny < 1) ny = 1;
    if (buttonsize < 8) buttonsize = 8;

    m_hParent = hParent;
    m_hInstance = hInstance ? hInstance : GetModuleHandleW(nullptr);
    m_nx = nx;
    m_ny = ny;
    m_buttonSize = buttonsize;
    if (baseTitle && *baseTitle) {
        m_baseTitle = baseTitle;
    }

    const size_t totalButtons = static_cast<size_t>(m_nx) * static_cast<size_t>(m_ny);
    if (m_buttons.size() != totalButtons) {
        ReleaseOwnedBitmaps();
        m_buttons.assign(totalButtons, ButtonItem{});
    }

    RegisterWindowClass();
    LoadExternalBitmaps();

    const int desiredClientW = m_padding * 2 + m_nx * m_buttonSize + (m_nx - 1) * m_gap;
    const int desiredClientH = m_padding * 2 + m_ny * m_buttonSize + (m_ny - 1) * m_gap;

    const DWORD dwStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN;
    const DWORD dwExStyle = WS_EX_TOOLWINDOW;

    RECT wr{ 0, 0, desiredClientW, desiredClientH };
    AdjustWindowRectEx(&wr, dwStyle, FALSE, dwExStyle);

    const int winW = static_cast<int>(wr.right - wr.left);
    const int winH = static_cast<int>(wr.bottom - wr.top);

    int posX = startX;
    int posY = startY;
    if (posX == CW_USEDEFAULT && m_hParent) {
        RECT pr{};
        if (GetWindowRect(m_hParent, &pr)) {
            posX = (std::max)(0, static_cast<int>(pr.left) - winW - 6);
            posY = static_cast<int>(pr.top) + 20;
        }
    }

    m_hWnd = CreateWindowExW(
        dwExStyle,
        kClassName,
        m_baseTitle.c_str(),
        dwStyle,
        posX,
        posY,
        winW,
        winH,
        m_hParent,
        nullptr,
        m_hInstance,
        this
    );

    if (!m_hWnd) {
        return false;
    }

    RECT cr{};
    GetClientRect(m_hWnd, &cr);
    RecalculateLayout(static_cast<int>(cr.right - cr.left), static_cast<int>(cr.bottom - cr.top));
    return true;
}

void MyToolWinClass::SetButtonBitmaps(const UINT* bitmapIds, size_t count) {
    ReleaseOwnedBitmaps();
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        m_buttons[i].bitmapId = (bitmapIds && i < count) ? bitmapIds[i] : 0;
        m_buttons[i].hBitmap = nullptr;
        m_buttons[i].ownsBitmap = false;
    }
    if (m_hWnd) {
        LoadExternalBitmaps();
        InvalidateRect(m_hWnd, nullptr, TRUE);
    }
}

void MyToolWinClass::SetButtonBitmapHandles(const HBITMAP* hBitmaps, size_t count) {
    ReleaseOwnedBitmaps();
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        m_buttons[i].bitmapId = 0;
        m_buttons[i].hBitmap = (hBitmaps && i < count) ? hBitmaps[i] : nullptr;
        m_buttons[i].ownsBitmap = false;
    }
    if (m_hWnd) {
        InvalidateRect(m_hWnd, nullptr, TRUE);
    }
}

void MyToolWinClass::SetButtonTooltips(const wchar_t* const* tooltips, size_t count) {
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (tooltips && i < count && tooltips[i]) {
            m_buttons[i].tooltip = tooltips[i];
        }
        else {
            m_buttons[i].tooltip.clear();
        }
    }
}

void MyToolWinClass::SetToggleableButtons(const bool* isToggleable, size_t count) {
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        m_buttons[i].toggleable = (isToggleable && i < count) ? isToggleable[i] : false;
        if (!m_buttons[i].toggleable) {
            m_buttons[i].checked = false;
        }
    }
    if (m_hWnd) {
        InvalidateRect(m_hWnd, nullptr, TRUE);
    }
}

void MyToolWinClass::SetButtonChecked(int buttonIndex, bool checked) {
    if (buttonIndex < 0 || static_cast<size_t>(buttonIndex) >= m_buttons.size()) {
        return;
    }
    ButtonItem& btn = m_buttons[static_cast<size_t>(buttonIndex)];
    btn.checked = btn.toggleable ? checked : false;
    if (m_hWnd) {
        InvalidateRect(m_hWnd, &btn.rect, TRUE);
    }
}

bool MyToolWinClass::IsButtonChecked(int buttonIndex) const {
    if (buttonIndex < 0 || static_cast<size_t>(buttonIndex) >= m_buttons.size()) {
        return false;
    }
    return m_buttons[static_cast<size_t>(buttonIndex)].checked;
}

void MyToolWinClass::Show(int nCmdShow) {
    if (m_hWnd) {
        ShowWindow(m_hWnd, nCmdShow);
        UpdateWindow(m_hWnd);
    }
}

void MyToolWinClass::Hide() {
    if (m_hWnd) {
        ShowWindow(m_hWnd, SW_HIDE);
        m_hoveredIndex = -1;
        m_pressedIndex = -1;
        SetWindowTextW(m_hWnd, m_baseTitle.c_str());
    }
}

void MyToolWinClass::Destroy() {
    if (m_hWnd) {
        DestroyWindow(m_hWnd);
        m_hWnd = nullptr;
    }
}

void MyToolWinClass::LoadExternalBitmaps() {
    if (!m_hInstance) return;
    for (auto& btn : m_buttons) {
        if (btn.bitmapId != 0 && !btn.hBitmap) {
            btn.hBitmap = static_cast<HBITMAP>(LoadImageW(
                m_hInstance,
                MAKEINTRESOURCEW(btn.bitmapId),
                IMAGE_BITMAP,
                m_buttonSize - 4,
                m_buttonSize - 4,
                LR_DEFAULTCOLOR
            ));
            if (btn.hBitmap) {
                btn.ownsBitmap = true;
            }
        }
    }
}

void MyToolWinClass::ReleaseOwnedBitmaps() {
    for (auto& btn : m_buttons) {
        if (btn.ownsBitmap && btn.hBitmap) {
            DeleteObject(btn.hBitmap);
        }
        btn.hBitmap = nullptr;
        btn.ownsBitmap = false;
    }
}

void MyToolWinClass::RecalculateLayout(int clientWidth, int clientHeight) {
    if (m_buttons.empty() || m_nx <= 0 || m_ny <= 0) return;

    const int availW = (std::max)(m_buttonSize, clientWidth - m_padding * 2);
    const int availH = (std::max)(m_buttonSize, clientHeight - m_padding * 2);

    const int cellW = (std::max)(8, (availW - (m_nx - 1) * m_gap) / m_nx);
    const int cellH = (std::max)(8, (availH - (m_ny - 1) * m_gap) / m_ny);
    const int side = (std::min)(cellW, cellH);

    const int gridW = m_nx * side + (m_nx - 1) * m_gap;
    const int gridH = m_ny * side + (m_ny - 1) * m_gap;
    const int offsetX = m_padding + (std::max)(0, (availW - gridW) / 2);
    const int offsetY = m_padding + (std::max)(0, (availH - gridH) / 2);

    for (int row = 0; row < m_ny; ++row) {
        for (int col = 0; col < m_nx; ++col) {
            const size_t idx = static_cast<size_t>(row) * static_cast<size_t>(m_nx) + static_cast<size_t>(col);
            RECT r{};
            r.left = offsetX + col * (side + m_gap);
            r.top = offsetY + row * (side + m_gap);
            r.right = r.left + side;
            r.bottom = r.top + side;
            m_buttons[idx].rect = r;
        }
    }
}

int MyToolWinClass::HitTestButton(int x, int y) const {
    POINT pt{ x, y };
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (PtInRect(&m_buttons[i].rect, pt)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void MyToolWinClass::UpdateTitleForHover(int hoveredIndex) {
    if (!m_hWnd) return;

    if (hoveredIndex >= 0 && static_cast<size_t>(hoveredIndex) < m_buttons.size()) {
        const std::wstring& tip = m_buttons[static_cast<size_t>(hoveredIndex)].tooltip;
        if (!tip.empty()) {
            std::wstring title = m_baseTitle + L" — " + tip;
            SetWindowTextW(m_hWnd, title.c_str());
            return;
        }
    }
    SetWindowTextW(m_hWnd, m_baseTitle.c_str());
}

void MyToolWinClass::DrawSingleButton(HDC hdc,
    const ButtonItem& btn,
    int index,
    bool isHovered,
    bool isPressedVisual) const {
    const RECT& r = btn.rect;
    const UINT edge = isPressedVisual ? EDGE_SUNKEN : (isHovered ? EDGE_RAISED : EDGE_ETCHED);
    DrawEdge(hdc, const_cast<RECT*>(&r), edge, BF_RECT | BF_SOFT);

    RECT inner = r;
    InflateRect(&inner, -2, -2);

    COLORREF bgColor = GetSysColor(COLOR_BTNFACE);
    if (btn.checked) {
        bgColor = RGB(190, 215, 255);
    }
    else if (isHovered) {
        bgColor = RGB(225, 235, 248);
    }

    HBRUSH hBrush = CreateSolidBrush(bgColor);
    FillRect(hdc, &inner, hBrush);
    DeleteObject(hBrush);

    if (btn.hBitmap) {
        BITMAP bm{};
        if (GetObjectW(btn.hBitmap, sizeof(BITMAP), &bm)) {
            HDC hMemDC = CreateCompatibleDC(hdc);
            HGDIOBJ hOldBmp = SelectObject(hMemDC, btn.hBitmap);

            const int iw = (std::max)(1, static_cast<int>(inner.right - inner.left) - 2);
            const int ih = (std::max)(1, static_cast<int>(inner.bottom - inner.top) - 2);
            const int dx = static_cast<int>(inner.left) + 1 + (isPressedVisual ? 1 : 0);
            const int dy = static_cast<int>(inner.top) + 1 + (isPressedVisual ? 1 : 0);

            StretchBlt(hdc, dx, dy, iw, ih, hMemDC, 0, 0, static_cast<int>(bm.bmWidth), static_cast<int>(bm.bmHeight), SRCCOPY);

            SelectObject(hMemDC, hOldBmp);
            DeleteDC(hMemDC);
        }
    }
    else {
        wchar_t buf[16]{};
        swprintf_s(buf, L"%d", index + 1);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
        RECT textRect = inner;
        if (isPressedVisual) {
            OffsetRect(&textRect, 1, 1);
        }
        DrawTextW(hdc, buf, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void MyToolWinClass::Paint(HDC hdc) {
    RECT cr{};
    GetClientRect(m_hWnd, &cr);
    HBRUSH hBg = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
    FillRect(hdc, &cr, hBg);
    DeleteObject(hBg);

    for (size_t i = 0; i < m_buttons.size(); ++i) {
        const int idx = static_cast<int>(i);
        const bool isHovered = (idx == m_hoveredIndex);
        const bool isPressedVisual = m_buttons[i].checked || (idx == m_pressedIndex && isHovered);
        DrawSingleButton(hdc, m_buttons[i], idx, isHovered, isPressedVisual);
    }
}

LRESULT CALLBACK MyToolWinClass::StaticWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MyToolWinClass* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MyToolWinClass*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hWnd;
    }
    else {
        self = reinterpret_cast<MyToolWinClass*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT MyToolWinClass::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE: {
        const int w = static_cast<int>(LOWORD(lParam));
        const int h = static_cast<int>(HIWORD(lParam));
        RecalculateLayout(w, h);
        InvalidateRect(m_hWnd, nullptr, TRUE);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(m_hWnd, &ps);
        Paint(hdc);
        EndPaint(m_hWnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!m_trackingMouse) {
            TRACKMOUSEEVENT tme{};
            tme.cbSize = sizeof(TRACKMOUSEEVENT);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = m_hWnd;
            if (TrackMouseEvent(&tme)) {
                m_trackingMouse = true;
            }
        }

        const int x = static_cast<short>(LOWORD(lParam));
        const int y = static_cast<short>(HIWORD(lParam));
        const int hit = HitTestButton(x, y);

        if (hit != m_hoveredIndex) {
            const int prevHover = m_hoveredIndex;
            m_hoveredIndex = hit;
            UpdateTitleForHover(m_hoveredIndex);

            if (prevHover >= 0 && static_cast<size_t>(prevHover) < m_buttons.size()) {
                InvalidateRect(m_hWnd, &m_buttons[static_cast<size_t>(prevHover)].rect, TRUE);
            }
            if (m_hoveredIndex >= 0 && static_cast<size_t>(m_hoveredIndex) < m_buttons.size()) {
                InvalidateRect(m_hWnd, &m_buttons[static_cast<size_t>(m_hoveredIndex)].rect, TRUE);
            }
        }
        return 0;
    }
    case WM_MOUSELEAVE: {
        m_trackingMouse = false;
        if (m_hoveredIndex >= 0 && static_cast<size_t>(m_hoveredIndex) < m_buttons.size()) {
            const int prev = m_hoveredIndex;
            m_hoveredIndex = -1;
            InvalidateRect(m_hWnd, &m_buttons[static_cast<size_t>(prev)].rect, TRUE);
        }
        UpdateTitleForHover(-1);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        const int x = static_cast<short>(LOWORD(lParam));
        const int y = static_cast<short>(HIWORD(lParam));
        const int hit = HitTestButton(x, y);
        if (hit >= 0) {
            m_pressedIndex = hit;
            SetCapture(m_hWnd);
            InvalidateRect(m_hWnd, &m_buttons[static_cast<size_t>(hit)].rect, TRUE);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        const int x = static_cast<short>(LOWORD(lParam));
        const int y = static_cast<short>(HIWORD(lParam));
        const int hit = HitTestButton(x, y);
        const int pressed = m_pressedIndex;

        if (GetCapture() == m_hWnd) {
            ReleaseCapture();
        }
        m_pressedIndex = -1;

        if (pressed >= 0 && pressed == hit && static_cast<size_t>(pressed) < m_buttons.size()) {
            ButtonItem& btn = m_buttons[static_cast<size_t>(pressed)];
            if (btn.toggleable) {
                btn.checked = !btn.checked;
            }
            InvalidateRect(m_hWnd, &btn.rect, TRUE);
            OnToolButtonClick(pressed, btn.checked);
        }
        else if (pressed >= 0 && static_cast<size_t>(pressed) < m_buttons.size()) {
            InvalidateRect(m_hWnd, &m_buttons[static_cast<size_t>(pressed)].rect, TRUE);
        }
        return 0;
    }
    case WM_CLOSE: {
        Hide();
        return 0;
    }
    case WM_DESTROY: {
        m_hWnd = nullptr;
        return 0;
    }
    default:
        return DefWindowProcW(m_hWnd, msg, wParam, lParam);
    }
}