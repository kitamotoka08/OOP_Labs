#pragma once
#include <windows.h>
#include <commctrl.h>
#include "Shape.h"
#include "MyTable.h"

#pragma comment(lib, "comctl32.lib")

#define MAX_SHAPES_LAB5 101

#define IDM_L5_SAVE_CSV      5001
#define IDM_L5_LOAD_CSV      5003
#define IDM_L5_SAVE_AS_CSV   5004
#define IDM_L5_TABLE         5002
#define IDM_L5_POINT         5011
#define IDM_L5_LINE          5012
#define IDM_L5_RECT          5013
#define IDM_L5_ELLIPSE       5014
#define IDM_L5_LINE_CIRCLES  5015
#define IDM_L5_CUBE_WIRE     5016
#define IDM_L5_ABOUT         5017

struct ShapeRecord {
    Shape* shape = nullptr;
    int mode = 0;
    long x1 = 0, y1 = 0, x2 = 0, y2 = 0;
};

class MyEditor {
public:
    static MyEditor& Instance();

    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    bool Init(HINSTANCE hInstance, int nCmdShow);
    int Run();

private:
    MyEditor() = default;
    ~MyEditor();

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

    HMENU BuildMenu();
    void BuildToolBar(HWND hWnd);
    HIMAGELIST BuildIconsList(HWND hWnd);
    Shape* CreateShapeByMode(int mode) const;
    const wchar_t* ModeName(int mode) const;
    void SelectTool(int mode, UINT cmdId, const wchar_t* uaName);
    void SaveCsv(HWND hWnd) const;
    void LoadCsv(HWND hWnd);
    bool LoadCsvFromPath(HWND hWnd, const wchar_t* path);
    void DeleteShapeAt(int index);
    int ModeFromName(const wchar_t* name) const;

    HINSTANCE m_hInst = nullptr;
    HWND m_hWnd = nullptr;
    HWND m_hToolBar = nullptr;
    HIMAGELIST m_hImgList = nullptr;
    MyTable m_table;

    ShapeRecord records[MAX_SHAPES_LAB5]{};
    int shapeCount = 0;
    int selectedIndex = -1;
    Shape* currentShape = nullptr;

    bool isDrawing = false;
    int currentMode = 1;
    long x1 = 0, y1 = 0, x2 = 0, y2 = 0;

    void SaveCsvAs(HWND hWnd) const;
    bool WriteCsvToPath(HWND hWnd, const wchar_t* path) const;
};