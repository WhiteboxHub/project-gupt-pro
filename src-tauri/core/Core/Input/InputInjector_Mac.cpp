#ifdef __APPLE__
#include "InputInjector.h"
#include <ApplicationServices/ApplicationServices.h>

namespace gupt { namespace core { namespace input {

class InputInjectorMac : public InputInjector {
public:
    bool Initialize() override {
        return true;
    }

    void IngestMouseEvent(const shared::MouseEvent& ev,
                          uint32_t frameW, uint32_t frameH) override {
        CGDirectDisplayID displayID = CGMainDisplayID();
        float screenW = CGDisplayPixelsWide(displayID);
        float screenH = CGDisplayPixelsHigh(displayID);

        CGPoint pos = CGPointMake(ev.normalizedX * screenW, ev.normalizedY * screenH);
        CGEventType type = kCGEventMouseMoved;

        if (ev.buttonId == 0) {
            type = ev.isDown ? kCGEventLeftMouseDown : kCGEventLeftMouseUp;
        } else if (ev.buttonId == 1) {
            type = ev.isDown ? kCGEventRightMouseDown : kCGEventRightMouseUp;
        }

        CGEventRef event = CGEventCreateMouseEvent(NULL, type, pos, (CGMouseButton)ev.buttonId);
        CGEventPost(kCGHIDEventTap, event);
        
        if (ev.wheelDelta != 0) {
            CGEventRef scroll = CGEventCreateScrollWheelEvent(NULL, kCGScrollEventUnitLine, 1, ev.wheelDelta / 120);
            CGEventPost(kCGHIDEventTap, scroll);
            CFRelease(scroll);
        }
        
        CFRelease(event);
    }

    void IngestKeyboardEvent(const shared::KeyboardEvent& ev) override {
        // Simple mapping for demonstration — in a full app we'd map USB HID scancodes to Mac Virtual Keys
        CGEventRef event = CGEventCreateKeyboardEvent(NULL, (CGKeyCode)ev.scancode, ev.isDown);
        CGEventPost(kCGHIDEventTap, event);
        CFRelease(event);
    }
};

std::unique_ptr<InputInjector> InputInjector::Create() {
    return std::make_unique<InputInjectorMac>();
}

}}} // namespace
#endif
