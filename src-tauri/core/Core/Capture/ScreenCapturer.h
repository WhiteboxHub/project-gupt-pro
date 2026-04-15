#pragma once
#include <vector>
#include <cstdint>
#include <memory>

namespace gupt { namespace core { namespace capture {

// Abstract interface — implemented separately per platform.
class ScreenCapturer {
public:
    virtual ~ScreenCapturer() = default;
    virtual bool Initialize() = 0;

    // Capture the primary display and encode it as JPEG.
    // jpegOut: compressed bytes, w/h: frame dimensions, quality: 1-100
    virtual bool CaptureNextFrameJpeg(std::vector<uint8_t>& jpegOut,
                                      uint32_t& w, uint32_t& h,
                                      int quality = 85) = 0;

    // Factory — returns the correct platform implementation.
    static std::unique_ptr<ScreenCapturer> Create();
};

}}} // namespace gupt::core::capture
