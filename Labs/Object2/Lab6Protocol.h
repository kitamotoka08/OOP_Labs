#pragma once
#include <windows.h>

constexpr const wchar_t* kClassLab6 = L"Lab6ManagerWindowClass";
constexpr const wchar_t* kClassObject2 = L"Lab6Object2WindowClass";
constexpr const wchar_t* kClassObject3 = L"Lab6Object3WindowClass";

constexpr UINT WM_LAB6_RUN_MATRIX = WM_APP + 101;
constexpr UINT WM_LAB6_CALC_DET = WM_APP + 102;
constexpr UINT WM_LAB6_SHUTDOWN = WM_APP + 103;

constexpr ULONG_PTR COPYDATA_PARAMS = 1;
constexpr ULONG_PTR COPYDATA_MATRIX = 2;

struct Lab6Params {
    int n;
    int minVal;
    int maxVal;
};
