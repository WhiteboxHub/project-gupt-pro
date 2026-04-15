#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include <shlwapi.h>
#include "ScreenCapturer.h"
#include <vector>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "shlwapi.lib")

namespace gupt { namespace core { namespace capture {

class ScreenCapturerWin : public ScreenCapturer {
    IWICImagingFactory* m_Factory = nullptr;
    int m_ScreenW = 0, m_ScreenH = 0;
    HDC m_ScreenDC = nullptr, m_MemDC = nullptr;
    HBITMAP m_Bmp = nullptr;

public:
    bool Initialize() override {
        CoInitialize(NULL);
        CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_Factory));
        m_ScreenDC = GetDC(nullptr);
        m_ScreenW  = GetSystemMetrics(SM_CXSCREEN);
        m_ScreenH  = GetSystemMetrics(SM_CYSCREEN);
        m_MemDC    = CreateCompatibleDC(m_ScreenDC);
        m_Bmp      = CreateCompatibleBitmap(m_ScreenDC, m_ScreenW, m_ScreenH);
        SelectObject(m_MemDC, m_Bmp);
        return true;
    }

    ~ScreenCapturerWin() {
        if (m_Bmp)      DeleteObject(m_Bmp);
        if (m_MemDC)    DeleteDC(m_MemDC);
        if (m_ScreenDC) ReleaseDC(nullptr, m_ScreenDC);
        if (m_Factory)  m_Factory->Release();
    }

    bool CaptureNextFrameJpeg(std::vector<uint8_t>& jpegOut,
                               uint32_t& w, uint32_t& h,
                               int quality) override {
        BitBlt(m_MemDC, 0, 0, m_ScreenW, m_ScreenH, m_ScreenDC, 0, 0, SRCCOPY);
        w = m_ScreenW; h = m_ScreenH;

        IWICBitmap* wicBitmap = nullptr;
        m_Factory->CreateBitmapFromHBITMAP(m_Bmp, NULL, WICBitmapUseAlpha, &wicBitmap);
        if (!wicBitmap) return false;

        IStream* stream = SHCreateMemStream(NULL, 0);
        IWICBitmapEncoder* encoder = nullptr;
        m_Factory->CreateEncoder(GUID_ContainerFormatJpeg, NULL, &encoder);
        encoder->Initialize(stream, WICBitmapEncoderNoCache);

        IWICBitmapFrameEncode* frame = nullptr;
        IPropertyBag2* props = nullptr;
        encoder->CreateNewFrame(&frame, &props);

        PROPBAG2 prop = {0}; prop.pstrName = (LPOLESTR)L"ImageQuality";
        VARIANT var; var.vt = VT_R4; var.fltVal = (float)quality / 100.0f;
        props->Write(1, &prop, &var);

        frame->Initialize(props);
        frame->SetSize(w, h);
        GUID fmt = GUID_WICPixelFormat24bppBGR;
        frame->SetPixelFormat(&fmt);
        frame->WriteSource(wicBitmap, NULL);
        frame->Commit();
        encoder->Commit();

        STATSTG stat;
        stream->Stat(&stat, STATFLAG_NONAME);
        jpegOut.resize((size_t)stat.cbSize.QuadPart);
        LARGE_INTEGER pos = {0};
        stream->Seek(pos, STREAM_SEEK_SET, NULL);
        ULONG read = 0;
        stream->Read(jpegOut.data(), (ULONG)jpegOut.size(), &read);

        frame->Release();
        encoder->Release();
        stream->Release();
        wicBitmap->Release();
        return true;
    }
};

std::unique_ptr<ScreenCapturer> ScreenCapturer::Create() {
    return std::make_unique<ScreenCapturerWin>();
}

}}} // namespace
#endif
