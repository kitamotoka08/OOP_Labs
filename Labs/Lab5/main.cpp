#include "MyEditor.h"

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE,
    _In_ LPWSTR,
    _In_ int nCmdShow) {
    MyEditor& editor = MyEditor::Instance();
    if (!editor.Init(hInstance, nCmdShow)) {
        return FALSE;
    }
    return editor.Run();
}