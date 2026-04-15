#ifdef __APPLE__
#include "ScreenCapturer.h"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <CoreFoundation/CoreFoundation.h>
#include <vector>

namespace gupt { namespace core { namespace capture {

class ScreenCapturerMac : public ScreenCapturer {
public:
    bool Initialize() override {
        return true;
    }

    bool CaptureNextFrameJpeg(std::vector<uint8_t>& jpegOut,
                               uint32_t& w, uint32_t& h,
                               int quality) override {
        CGDirectDisplayID displayID = CGMainDisplayID();
        CGImageRef image = CGDisplayCreateImage(displayID);
        if (!image) return false;

        w = (uint32_t)CGImageGetWidth(image);
        h = (uint32_t)CGImageGetHeight(image);

        CFMutableDataRef data = CFDataCreateMutable(kCFAllocatorDefault, 0);
        CGImageDestinationRef destination = CGImageDestinationCreateWithData(data, kUTTypeJPEG, 1, NULL);
        
        float q = quality / 100.0f;
        CFNumberRef qualityNum = CFNumberCreate(kCFAllocatorDefault, kCFNumberFloatType, &q);
        CFDictionaryRef opts = CFDictionaryCreate(kCFAllocatorDefault,
                                                 (const void**)&kCGImageDestinationLossyCompressionQuality,
                                                 (const void**)&qualityNum, 1,
                                                 &kCFCopyStringDictionaryKeyCallBacks,
                                                 &kCFTypeDictionaryValueCallBacks);

        CGImageDestinationAddImage(destination, image, opts);
        CGImageDestinationFinalize(destination);

        jpegOut.assign(CFDataGetBytePtr(data), CFDataGetBytePtr(data) + CFDataGetLength(data));

        CFRelease(opts);
        CFRelease(qualityNum);
        CFRelease(destination);
        CFRelease(data);
        CGImageRelease(image);
        
        return !jpegOut.empty();
    }
};

std::unique_ptr<ScreenCapturer> ScreenCapturer::Create() {
    return std::make_unique<ScreenCapturerMac>();
}

}}} // namespace
#endif
