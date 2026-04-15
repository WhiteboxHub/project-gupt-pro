#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <cstring>

namespace gupt {
namespace shared {

// ─── Data-channel message types (sent over the direct TCP connection) ─────────
enum class MessageType : uint8_t {
    ConnectRequest  = 1,
    ConnectResponse = 2,
    FrameData       = 3,
    MouseEvent      = 4,
    KeyboardEvent   = 5,
    Heartbeat       = 6,
    Disconnect      = 7,
    ClipboardData   = 8,
};

static constexpr uint32_t PROTOCOL_VERSION = 2;

#pragma pack(push, 1)

struct MessageHeader {
    MessageType type;
    uint32_t    payloadSize;
};

// Client → Host: first message after TCP connect
struct ConnectRequest {
    char     sessionId[16];    // session ID obtained from signal server
    uint32_t clientVersion;    // must match PROTOCOL_VERSION
};

// Host → Client: accept / reject
struct ConnectResponse {
    bool     accepted;
    char     reason[128];
    uint32_t serverVersion;
};

struct FrameDataHeader {
    uint32_t frameNumber;
    uint32_t width;
    uint32_t height;
    uint32_t bpp;            // bits per pixel (24 for JPEG RGB)
    bool     isDelta;
    uint64_t timestampMs;
    // Followed by JPEG-compressed pixel bytes
};

// Mouse: normalized coords so resolution differences don't matter
struct MouseEvent {
    float   normalizedX;   // 0.0 – 1.0
    float   normalizedY;   // 0.0 – 1.0
    uint8_t buttonId;      // 0=left 1=right 2=middle 255=move-only
    bool    isDown;
    int32_t wheelDelta;
};

// KeyboardEvent uses SDL2 scancodes (USB HID positions) — same on all OSes.
// The HOST converts them to its own platform VK / CGKeyCode.
struct KeyboardEvent {
    uint32_t scancode;   // SDL_Scancode
    bool     isDown;
};

#pragma pack(pop)

// ─── Serialization helpers ────────────────────────────────────────────────────
template <typename T>
inline std::vector<uint8_t> SerializeMessage(MessageType type, const T& payload) {
    std::vector<uint8_t> buf(sizeof(MessageHeader) + sizeof(T));
    auto* hdr        = reinterpret_cast<MessageHeader*>(buf.data());
    hdr->type        = type;
    hdr->payloadSize = static_cast<uint32_t>(sizeof(T));
    std::memcpy(buf.data() + sizeof(MessageHeader), &payload, sizeof(T));
    return buf;
}

inline std::vector<uint8_t> SerializeFrame(const FrameDataHeader& fhdr,
                                            const std::vector<uint8_t>& pixels) {
    uint32_t payloadSize = sizeof(FrameDataHeader) + static_cast<uint32_t>(pixels.size());
    std::vector<uint8_t> buf(sizeof(MessageHeader) + payloadSize);
    auto* hdr        = reinterpret_cast<MessageHeader*>(buf.data());
    hdr->type        = MessageType::FrameData;
    hdr->payloadSize = payloadSize;
    std::memcpy(buf.data() + sizeof(MessageHeader),                    &fhdr,         sizeof(FrameDataHeader));
    std::memcpy(buf.data() + sizeof(MessageHeader) + sizeof(FrameDataHeader),
                pixels.data(), pixels.size());
    return buf;
}

inline bool DeserializeFrame(const std::vector<uint8_t>& payload,
                             FrameDataHeader& fhdr,
                             std::vector<uint8_t>& pixels) {
    if (payload.size() < sizeof(FrameDataHeader)) return false;
    std::memcpy(&fhdr, payload.data(), sizeof(FrameDataHeader));
    size_t pixelSize = payload.size() - sizeof(FrameDataHeader);
    if (pixelSize > 0) {
        pixels.resize(pixelSize);
        std::memcpy(pixels.data(), payload.data() + sizeof(FrameDataHeader), pixelSize);
    }
    return true;
}

inline std::vector<uint8_t> SerializeClipboard(const std::string& utf8) {
    uint32_t len = static_cast<uint32_t>(utf8.size());
    std::vector<uint8_t> buf(sizeof(MessageHeader) + len);
    auto* hdr        = reinterpret_cast<MessageHeader*>(buf.data());
    hdr->type        = MessageType::ClipboardData;
    hdr->payloadSize = len;
    if (len > 0)
        std::memcpy(buf.data() + sizeof(MessageHeader), utf8.data(), len);
    return buf;
}

} // namespace shared
} // namespace gupt
