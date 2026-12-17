#include "Lab3Window.h"

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE,
    _In_ LPWSTR,
    _In_ int nCmdShow) {
    Lab3Window app;
    if (!app.Create(hInstance, nCmdShow)) {
        return FALSE;
    }
    return app.Run();
}