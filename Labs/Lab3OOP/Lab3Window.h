#pragma once
#include <windows.h>
#include <commctrl.h>
#include "shape.h"

#pragma comment(lib, "comctl32.lib")

#define MAX_SHAPES_LAB3 101

#define IDM_L3_POINT    3001
#define IDM_L3_LINE     3002
#define IDM_L3_RECT     3003
#define IDM_L3_ELLIPSE  3004
#define IDM_L3_EXIT     3005
#define IDM_L3_ABOUT    3006

class Lab3Window {
public:
    Lab3Window();
    ~Lab3Window();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    int Run();

    static LRESULT CALLBACK StaticWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

    LRESULT OnCreate(HWND hWnd);
    LRESULT OnSize(HWND hWnd, LPARAM lParam);
    LRESULT OnCommand(HWND hWnd, WPARAM wParam);
    LRESULT OnNotify(HWND hWnd, WPARAM wParam, LPARAM lParam);
    LRESULT OnLButtonDown(HWND hWnd, LPARAM lParam);
    LRESULT OnMouseMove(HWND hWnd, LPARAM lParam);
    LRESULT OnLButtonUp(HWND hWnd, LPARAM lParam);
    LRESULT OnPaint(HWND hWnd);
    LRESULT OnDestroy(HWND hWnd);

private:
    HMENU CreateMenuBar();
    void CreateToolBar(HWND hWnd);
    HIMAGELIST CreateIconsImageList(HWND hWnd);
    void SetShapeMode(int mode, UINT cmdId, const wchar_t* uaName);

    HINSTANCE m_hInst = nullptr;
    HWND m_hWnd = nullptr;
    HWND m_hToolBar = nullptr;
    HIMAGELIST m_hImgList = nullptr;

    Shape* pcshape[MAX_SHAPES_LAB3]{};
    int shapeCount = 0;
    Shape* currentShape = nullptr;

    bool isDrawing = false;
    int currentMode = 1;
    long x1 = 0, y1 = 0, x2 = 0, y2 = 0;
};