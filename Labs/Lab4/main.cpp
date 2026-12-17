#include "MyEditor.h"

static MyEditor g_editor;

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE,
    _In_ LPWSTR,
    _In_ int nCmdShow) {
    if (!g_editor.Init(hInstance, nCmdShow)) {
        return FALSE;
    }
    return g_editor.Run();
}