#pragma once
#include <cstdint>
#include <memory>
#include "../../Shared/Protocol.h"

namespace gupt { namespace core { namespace input {

// Abstract input injector interface — platform implementations per OS.
class InputInjector {
public:
    virtual ~InputInjector() = default;
    virtual bool Initialize() = 0;

    // Inject a mouse event (based on normalized coords + frame dimensions)
    virtual void IngestMouseEvent(const shared::MouseEvent& ev,
                                  uint32_t frameW, uint32_t frameH) = 0;

    // Inject a keyboard event (SDL2 scancode — converted to platform key here)
    virtual void IngestKeyboardEvent(const shared::KeyboardEvent& ev) = 0;

    // Factory — returns the correct platform implementation.
    static std::unique_ptr<InputInjector> Create();
};

}}} // namespace gupt::core::input
