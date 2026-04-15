// Windows Input Injector — uses SendInput (same as project-gupt-windows-app).
// SDL2 scancodes are USB HID codes; we map them to Windows VK codes here.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "InputInjector.h"

namespace gupt { namespace core { namespace input {

// ─── Scancode → Windows Virtual Key ─────────────────────────────────────
static WORD ScancodeToVK(uint32_t sc) {
    // Common mappings (USB HID position codes)
    static const WORD table[] = {
        0,0,0,0,
        'A','B','C','D','E','F','G','H','I','J','K','L','M',  // 4-16
        'N','O','P','Q','R','S','T','U','V','W','X','Y','Z',  // 17-29
        '1','2','3','4','5','6','7','8','9','0',               // 30-39
        VK_RETURN, VK_ESCAPE, VK_BACK, VK_TAB, VK_SPACE,     // 40-44
        VK_OEM_MINUS, VK_OEM_PLUS,                            // 45-46
        VK_OEM_4, VK_OEM_6, VK_OEM_5,                        // 47-49
        0, VK_OEM_1, VK_OEM_7, VK_OEM_3,                     // 50-53
        VK_OEM_COMMA, VK_OEM_PERIOD, VK_OEM_2,               // 54-56
        VK_CAPITAL,                                           // 57
        VK_F1,VK_F2,VK_F3,VK_F4,VK_F5,VK_F6,               // 58-63
        VK_F7,VK_F8,VK_F9,VK_F10,VK_F11,VK_F12,            // 64-69
        VK_SNAPSHOT, VK_SCROLL, VK_PAUSE,                    // 70-72
        VK_INSERT, VK_HOME, VK_PRIOR, VK_DELETE,             // 73-76
        VK_END, VK_NEXT, VK_RIGHT, VK_LEFT, VK_DOWN, VK_UP, // 77-82
    };
    if (sc < sizeof(table)/sizeof(table[0])) return table[sc];
    // Mapping for CTRL, SHIFT, ALT, GUI if they fallback
    if (sc == 224 || sc == 228)  return VK_CONTROL;
    if (sc == 225 || sc == 229)  return VK_SHIFT;
    if (sc == 226 || sc == 230)  return VK_MENU;
    if (sc == 227 || sc == 231)  return VK_LWIN;
    return 0;
}

class InputInjectorWin : public InputInjector {
    uint32_t m_LastW = 0, m_LastH = 0;
public:
    bool Initialize() override { return true; }

    void IngestMouseEvent(const shared::MouseEvent& ev,
                          uint32_t frameW, uint32_t frameH) override {
        m_LastW = frameW; m_LastH = frameH;

        INPUT in{};  in.type = INPUT_MOUSE;
        // Convert normalized coords → screen pixels
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);

        in.mi.dx = static_cast<LONG>(ev.normalizedX * sw * 65535.0f / sw);
        in.mi.dy = static_cast<LONG>(ev.normalizedY * sh * 65535.0f / sh);
        in.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE;

        if (ev.buttonId == 255) { /* move only */ }
        else if (ev.buttonId == 0) in.mi.dwFlags |= ev.isDown ? MOUSEEVENTF_LEFTDOWN   : MOUSEEVENTF_LEFTUP;
        else if (ev.buttonId == 1) in.mi.dwFlags |= ev.isDown ? MOUSEEVENTF_RIGHTDOWN  : MOUSEEVENTF_RIGHTUP;
        else if (ev.buttonId == 2) in.mi.dwFlags |= ev.isDown ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;

        if (ev.wheelDelta != 0) {
            in.mi.dwFlags   |= MOUSEEVENTF_WHEEL;
            in.mi.mouseData  = static_cast<DWORD>(ev.wheelDelta);
        }
        SendInput(1, &in, sizeof(INPUT));
    }

    void IngestKeyboardEvent(const shared::KeyboardEvent& ev) override {
        WORD vk = ScancodeToVK(ev.scancode);
        if (!vk) return;
        INPUT in{};  in.type = INPUT_KEYBOARD;
        in.ki.wVk    = vk;
        in.ki.dwFlags = ev.isDown ? 0 : KEYEVENTF_KEYUP;
        SendInput(1, &in, sizeof(INPUT));
    }
};

std::unique_ptr<InputInjector> InputInjector::Create() {
    return std::make_unique<InputInjectorWin>();
}

}}} // namespace
#endif // _WIN32
