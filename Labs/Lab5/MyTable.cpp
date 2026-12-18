#include "MyTable.h"

namespace {
    constexpr const wchar_t* kTableClass = L"Lab5MyTableWindowClass";
    constexpr int kIdList = 6001;
    constexpr int kIdBtnDelete = 6002;
}

MyTable::~MyTable() {
    Close();
}

void MyTable::SetCallbacks(SelectCallback onSelect, DeleteCallback onDelete) {
    m_onSelect = std::move(onSelect);
    m_onDelete = std::move(onDelete);
}

bool MyTable::Create(HINSTANCE hInst, HWND hParent) {
    if (m_hWnd) return true;

    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MyTable::WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kTableClass;
    RegisterClassExW(&wc);

    m_hWnd = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        kTableClass,
        L"Таблиця графічних об’єктів",
        WS_OVERLAPPEDWINDOW & ~WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 480, 300,
        hParent, nullptr, hInst, this
    );
    if (!m_hWnd) return false;

    m_hList = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 460, 220,
        m_hWnd, reinterpret_cast<HMENU>(kIdList), hInst, nullptr
    );
    ListView_SetExtendedListViewStyle(m_hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    const wchar_t* cols[5] = { L"Назва", L"x1", L"y1", L"x2", L"y2" };
    const int widths[5] = { 160, 70, 70, 70, 70 };
    for (int i = 0; i < 5; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = const_cast<LPWSTR>(cols[i]);
        col.cx = widths[i];
        ListView_InsertColumn(m_hList, i, &col);
    }

    m_hBtnDelete = CreateWindowExW(
        0, L"BUTTON", L"Видалити вибраний",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        8, 228, 160, 28,
        m_hWnd, reinterpret_cast<HMENU>(kIdBtnDelete), hInst, nullptr
    );

    ResizeControls(m_hWnd);
    return true;
}

void MyTable::ResizeControls(HWND hWnd) {
    if (!m_hList) return;
    RECT rc{};
    GetClientRect(hWnd, &rc);
    int btnH = 28;
    int pad = 6;
    MoveWindow(m_hList, 0, 0, rc.right, rc.bottom - btnH - pad * 2, TRUE);
    if (m_hBtnDelete) {
        MoveWindow(m_hBtnDelete, pad, rc.bottom - btnH - pad, 160, btnH, TRUE);
    }
}

void MyTable::Toggle(HWND hParent) {
    if (!m_hWnd) return;
    ShowWindow(m_hWnd, IsWindowVisible(m_hWnd) ? SW_HIDE : SW_SHOW);
    if (IsWindowVisible(m_hWnd)) {
        SetWindowPos(m_hWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        UpdateWindow(hParent);
    }
}

void MyTable::Close() {
    if (m_hWnd) {
        DestroyWindow(m_hWnd);
        m_hWnd = nullptr;
        m_hList = nullptr;
        m_hBtnDelete = nullptr;
        m_rowCount = 0;
    }
}

void MyTable::Clear() {
    if (m_hList) {
        ListView_DeleteAllItems(m_hList);
        m_rowCount = 0;
    }
}

void MyTable::AddRow(const wchar_t* name, long x1, long y1, long x2, long y2) {
    if (!m_hList) return;

    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = m_rowCount;
    item.pszText = const_cast<LPWSTR>(name);
    ListView_InsertItem(m_hList, &item);

    wchar_t buf[32];
    long vals[4] = { x1, y1, x2, y2 };
    for (int i = 0; i < 4; ++i) {
        wsprintfW(buf, L"%ld", vals[i]);
        ListView_SetItemText(m_hList, m_rowCount, i + 1, buf);
    }
    ++m_rowCount;
}

void MyTable::RemoveRow(int index) {
    if (!m_hList || index < 0 || index >= m_rowCount) return;
    ListView_DeleteItem(m_hList, index);
    --m_rowCount;
}

bool MyTable::IsVisible() const {
    return m_hWnd && IsWindowVisible(m_hWnd);
}

LRESULT CALLBACK MyTable::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MyTable* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MyTable*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hWnd;
    }
    else {
        self = reinterpret_cast<MyTable*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }

    switch (msg) {
    case WM_SIZE:
        if (self) self->ResizeControls(hWnd);
        return 0;

    case WM_COMMAND:
        if (self && LOWORD(wParam) == kIdBtnDelete && self->m_hList) {
            int sel = ListView_GetNextItem(self->m_hList, -1, LVNI_SELECTED);
            if (sel >= 0 && self->m_onDelete) {
                self->m_onDelete(sel);
            }
        }
        return 0;

    case WM_NOTIFY:
        if (self && lParam) {
            auto* nm = reinterpret_cast<NMHDR*>(lParam);
            if (nm->idFrom == kIdList && nm->code == LVN_ITEMCHANGED) {
                auto* nmlv = reinterpret_cast<NMLISTVIEW*>(lParam);
                if ((nmlv->uChanged & LVIF_STATE) && (nmlv->uNewState & LVIS_SELECTED)) {
                    if (self->m_onSelect) self->m_onSelect(nmlv->iItem);
                }
                else if ((nmlv->uChanged & LVIF_STATE) && (nmlv->uOldState & LVIS_SELECTED) && !(nmlv->uNewState & LVIS_SELECTED)) {
                    if (self->m_onSelect) self->m_onSelect(-1);
                }
            }
            else if (nm->idFrom == kIdList && nm->code == LVN_KEYDOWN) {
                auto* kd = reinterpret_cast<NMLVKEYDOWN*>(lParam);
                if (kd->wVKey == VK_DELETE) {
                    int sel = ListView_GetNextItem(self->m_hList, -1, LVNI_SELECTED);
                    if (sel >= 0 && self->m_onDelete) {
                        self->m_onDelete(sel);
                    }
                }
            }
        }
        return 0;

    case WM_CLOSE:
        ShowWindow(hWnd, SW_HIDE);
        return 0;

    case WM_DESTROY:
        if (self) {
            self->m_hWnd = nullptr;
            self->m_hList = nullptr;
            self->m_hBtnDelete = nullptr;
        }
        return 0;

    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
}