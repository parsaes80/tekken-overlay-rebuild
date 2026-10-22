#include "DataAccess/WindowProcedureHandler.h"

namespace TekkenOverlayCommon::DataAccess {

WindowProcedureHandler::WindowProcedureHandler(HWND window, std::function<bool()> isMenuVisible)
    : m_window(window), m_isMenuVisible(std::move(isMenuVisible))
{
}

WindowProcedureHandler::~WindowProcedureHandler()
{
    Restore();
}

void WindowProcedureHandler::Install()
{
    m_originalUserData = SetWindowLongPtrA(m_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    m_originalWndProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(m_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WndProc)));
    m_installed = true;
}

void WindowProcedureHandler::Restore()
{
    if (!m_installed)
        return;
    SetWindowLongPtrA(m_window, GWLP_USERDATA, m_originalUserData);
    SetWindowLongPtrA(m_window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(m_originalWndProc));
    m_installed = false;
}

// 0x18007c100 / 0x18007c140
LRESULT CALLBACK WindowProcedureHandler::WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto self = reinterpret_cast<WindowProcedureHandler*>(GetWindowLongPtrA(window, GWLP_USERDATA));
    self->Message.Emit(window, message, wParam, lParam);

    if (self->m_isMenuVisible()) {
        switch (message) { // table @0x1801238a0: moves, button-downs, double-clicks, wheel
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONDBLCLK:
        case WM_MOUSEWHEEL:
        case WM_XBUTTONDOWN:
        case WM_XBUTTONDBLCLK:
        case 0x78:       // also in the original table (not a mouse message)
        case 0xFFFFFFFF: // also in the original table
            return 0;
        }
    }
    return CallWindowProcA(self->m_originalWndProc, window, message, wParam, lParam);
}

} // namespace TekkenOverlayCommon::DataAccess
