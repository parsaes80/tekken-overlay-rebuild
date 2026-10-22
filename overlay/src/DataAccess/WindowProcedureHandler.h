#pragma once
// TekkenOverlayCommon::DataAccess::WindowProcedureHandler (ctor 0x18007bf00).
// Subclasses the game window (GWLP_USERDATA = this, GWLP_WNDPROC = WndProc), emits every
// message, and swallows mouse input while the menu is open.

#include <windows.h>

#include <functional>

#include "Common/Signal.h"

namespace TekkenOverlayCommon::DataAccess {

class WindowProcedureHandler {
public:
    WindowProcedureHandler(HWND window, std::function<bool()> isMenuVisible);
    ~WindowProcedureHandler();

    void Install(); // 0x18007c0b0
    void Restore(); // 0x18007c060

    Signal<HWND, UINT, WPARAM, LPARAM> Message;

private:
    static LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    HWND m_window;
    std::function<bool()> m_isMenuVisible;
    WNDPROC m_originalWndProc = nullptr;
    LONG_PTR m_originalUserData = 0;
    bool m_installed = false;
};

} // namespace TekkenOverlayCommon::DataAccess
