#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <algorithm>
#include <windows.h>
#include <vector>
#include <string>

class MyToolWinClass {
public:
    MyToolWinClass();
    virtual ~MyToolWinClass();

    bool Create(HWND hParent,
        HINSTANCE hInstance,
        int nx,
        int ny,
        int buttonsize,
        const wchar_t* baseTitle = L"ToolWin",
        int startX = CW_USEDEFAULT,
        int startY = CW_USEDEFAULT);

    void SetButtonBitmaps(const UINT* bitmapIds, size_t count);
    void SetButtonBitmapHandles(const HBITMAP* hBitmaps, size_t count);
    void SetButtonTooltips(const wchar_t* const* tooltips, size_t count);
    void SetToggleableButtons(const bool* isToggleable, size_t count);

    void SetButtonChecked(int buttonIndex, bool checked);
    bool IsButtonChecked(int buttonIndex) const;

    void Show(int nCmdShow = SW_SHOW);
    void Hide();
    void Destroy();
    HWND GetHwnd() const { return m_hWnd; }

protected:
    virtual void OnToolButtonClick(int buttonIndex, bool isChecked) = 0;

private:
    struct ButtonItem {
        UINT bitmapId = 0;
        HBITMAP hBitmap = nullptr;
        bool ownsBitmap = false;
        std::wstring tooltip;
        bool toggleable = false;
        bool checked = false;
        RECT rect{ 0, 0, 0, 0 };
    };

    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void RegisterWindowClass();
    void RecalculateLayout(int clientWidth, int clientHeight);
    void LoadExternalBitmaps();
    void ReleaseOwnedBitmaps();
    int HitTestButton(int x, int y) const;
    void UpdateTitleForHover(int hoveredIndex);
    void Paint(HDC hdc);
    void DrawSingleButton(HDC hdc, const ButtonItem& btn, int index, bool isHovered, bool isPressedVisual) const;

    HWND m_hWnd = nullptr;
    HWND m_hParent = nullptr;
    HINSTANCE m_hInstance = nullptr;

    int m_nx = 1;
    int m_ny = 1;
    int m_buttonSize = 24;
    int m_gap = 2;
    int m_padding = 4;

    std::wstring m_baseTitle = L"ToolWin";
    std::vector<ButtonItem> m_buttons;

    int m_hoveredIndex = -1;
    int m_pressedIndex = -1;
    bool m_trackingMouse = false;

    static constexpr const wchar_t* kClassName = L"MyToolWinClassWindow";
};