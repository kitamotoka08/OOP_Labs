#pragma once
#include <windows.h>
#include <commctrl.h>
#include <functional>

class MyTable {
public:
    using SelectCallback = std::function<void(int index)>;
    using DeleteCallback = std::function<void(int index)>;

    MyTable() = default;
    ~MyTable();

    void SetCallbacks(SelectCallback onSelect, DeleteCallback onDelete);

    bool Create(HINSTANCE hInst, HWND hParent);
    void Toggle(HWND hParent);
    void Close();
    void Clear();
    void AddRow(const wchar_t* name, long x1, long y1, long x2, long y2);
    void RemoveRow(int index);
    bool IsVisible() const;

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void ResizeControls(HWND hWnd);

    HWND m_hWnd = nullptr;
    HWND m_hList = nullptr;
    HWND m_hBtnDelete = nullptr;
    int m_rowCount = 0;

    SelectCallback m_onSelect;
    DeleteCallback m_onDelete;
};