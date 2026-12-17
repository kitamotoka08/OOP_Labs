#pragma once
#include <windows.h>
#include <commctrl.h>
#include "Shape.h"

#pragma comment(lib, "comctl32.lib")

#define MAX_SHAPES_LAB4 101

#define IDM_L4_POINT         4001
#define IDM_L4_LINE          4002
#define IDM_L4_RECT          4003
#define IDM_L4_ELLIPSE       4004
#define IDM_L4_LINE_CIRCLES  4005
#define IDM_L4_CUBE_WIRE     4006
#define IDM_L4_ABOUT         4007

class MyEditor {
public:
    MyEditor();
    ~MyEditor();

    bool Init(HINSTANCE hInstance, int nCmdShow);
    int Run();

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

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
    HMENU BuildMenu();
    void BuildToolBar(HWND hWnd);
    HIMAGELIST BuildIconsList(HWND hWnd);
    Shape* CreateShapeByMode(int mode) const;
    void SelectTool(int mode, UINT cmdId, const wchar_t* uaName);

    HINSTANCE m_hInst = nullptr;
    HWND m_hWnd = nullptr;
    HWND m_hToolBar = nullptr;
    HIMAGELIST m_hImgList = nullptr;

    Shape* pcshape[MAX_SHAPES_LAB4]{};
    int shapeCount = 0;
    Shape* currentShape = nullptr;

    bool isDrawing = false;
    int currentMode = 1;
    long x1 = 0, y1 = 0, x2 = 0, y2 = 0;
};