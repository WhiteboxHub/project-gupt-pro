#pragma once
#include "SocketUtils.h"
#include <functional>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include "../../Shared/Protocol.h"

namespace gupt {
namespace core {
namespace network {

using MessageCallback = std::function<void(shared::MessageType, const std::vector<uint8_t>&)>;

// ─── TcpServer ────────────────────────────────────────────────────────────────
class TcpServer {
public:
    explicit TcpServer(uint16_t port);
    ~TcpServer();

    bool Start();
    void Stop();
    bool SendRaw(const std::vector<uint8_t>& data);
    bool HasClient() const;
    void SetMessageCallback(MessageCallback cb) { m_Callback = std::move(cb); }

private:
    void AcceptLoop();
    void ReceiveLoop(socket_t clientSock);

    uint16_t                          m_Port;
    socket_t                          m_ListenSock = INVALID_SOCKET_VAL;
    socket_t                          m_ClientSock = INVALID_SOCKET_VAL;
    mutable std::mutex                m_SendMutex;
    std::atomic<bool>                 m_Running{false};
    std::thread                       m_AcceptThread;
    MessageCallback                   m_Callback;
};

// ─── TcpClient ────────────────────────────────────────────────────────────────
class TcpClient {
public:
    TcpClient();
    ~TcpClient();

    bool Connect(const std::string& host, uint16_t port);
    void Disconnect();
    bool SendRaw(const std::vector<uint8_t>& data);
    bool IsConnected() const { return m_Connected.load(); }
    void SetMessageCallback(MessageCallback cb) { m_Callback = std::move(cb); }

private:
    void ReceiveLoop();

    socket_t                     m_Sock = INVALID_SOCKET_VAL;
    std::atomic<bool>            m_Connected{false};
    mutable std::mutex           m_SendMutex;
    std::thread                  m_RecvThread;
    MessageCallback              m_Callback;
};

} // namespace network
} // namespace core
} // namespace gupt
