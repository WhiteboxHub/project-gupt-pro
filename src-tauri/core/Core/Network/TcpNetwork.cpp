#include "TcpNetwork.h"
#include <iostream>

namespace gupt { namespace core { namespace network {

// ─── Framing helpers ──────────────────────────────────────────────────────────
static void ProcessIncoming(std::vector<uint8_t>& msgBuf, size_t& readPos,
                             const MessageCallback& cb) {
    while (msgBuf.size() - readPos >= sizeof(shared::MessageHeader)) {
        auto* hdr = reinterpret_cast<shared::MessageHeader*>(msgBuf.data() + readPos);
        uint32_t total = sizeof(shared::MessageHeader) + hdr->payloadSize;
        if (total > 150'000'000u) { readPos = msgBuf.size(); return; } // sanity
        if (msgBuf.size() - readPos < total) break;

        std::vector<uint8_t> payload(
            msgBuf.data() + readPos + sizeof(shared::MessageHeader),
            msgBuf.data() + readPos + total);
        if (cb) cb(hdr->type, payload);
        readPos += total;
    }
    if (readPos > msgBuf.size() / 2) {
        msgBuf.erase(msgBuf.begin(), msgBuf.begin() + readPos);
        readPos = 0;
    }
}

// ─── TcpServer ────────────────────────────────────────────────────────────────
TcpServer::TcpServer(uint16_t port) : m_Port(port) {
    InitNetwork();
}

TcpServer::~TcpServer() { Stop(); }

bool TcpServer::Start() {
    m_ListenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (m_ListenSock == INVALID_SOCKET_VAL) return false;

    int opt = 1;
    setsockopt(m_ListenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(m_Port);

    if (bind(m_ListenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR_VAL) {
        CLOSE_SOCKET(m_ListenSock);
        m_ListenSock = INVALID_SOCKET_VAL;
        return false;
    }

    if (listen(m_ListenSock, 1) == SOCKET_ERROR_VAL) {
        CLOSE_SOCKET(m_ListenSock);
        m_ListenSock = INVALID_SOCKET_VAL;
        return false;
    }

    m_Running = true;
    m_AcceptThread = std::thread(&TcpServer::AcceptLoop, this);
    return true;
}

void TcpServer::Stop() {
    m_Running = false;
    if (m_ListenSock != INVALID_SOCKET_VAL) {
        CLOSE_SOCKET(m_ListenSock);
        m_ListenSock = INVALID_SOCKET_VAL;
    }
    {
        std::lock_guard<std::mutex> lk(m_SendMutex);
        if (m_ClientSock != INVALID_SOCKET_VAL) {
            CLOSE_SOCKET(m_ClientSock);
            m_ClientSock = INVALID_SOCKET_VAL;
        }
    }
    if (m_AcceptThread.joinable()) m_AcceptThread.join();
}

bool TcpServer::HasClient() const {
    std::lock_guard<std::mutex> lk(m_SendMutex);
    return m_ClientSock != INVALID_SOCKET_VAL;
}

bool TcpServer::SendRaw(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lk(m_SendMutex);
    if (m_ClientSock == INVALID_SOCKET_VAL) return false;
    int n = send(m_ClientSock, (const char*)data.data(), (int)data.size(), 0);
    return n != SOCKET_ERROR_VAL;
}

void TcpServer::AcceptLoop() {
    while (m_Running) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        socket_t s = accept(m_ListenSock, (sockaddr*)&clientAddr, &clientLen);
        if (s == INVALID_SOCKET_VAL) {
            if (m_Running) std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        int nodelay = 1;
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&nodelay, sizeof(nodelay));

        {
            std::lock_guard<std::mutex> lk(m_SendMutex);
            if (m_ClientSock != INVALID_SOCKET_VAL) CLOSE_SOCKET(m_ClientSock);
            m_ClientSock = s;
        }
        ReceiveLoop(s);
    }
}

void TcpServer::ReceiveLoop(socket_t s) {
    std::vector<uint8_t> buf(65536), msgBuf;
    size_t readPos = 0;
    while (m_Running) {
        int n = recv(s, (char*)buf.data(), (int)buf.size(), 0);
        if (n <= 0) break;
        msgBuf.insert(msgBuf.end(), buf.begin(), buf.begin() + n);
        ProcessIncoming(msgBuf, readPos, m_Callback);
    }
    if (m_Callback) m_Callback(shared::MessageType::Disconnect, {});
    std::lock_guard<std::mutex> lk(m_SendMutex);
    if (m_ClientSock == s) {
        CLOSE_SOCKET(m_ClientSock);
        m_ClientSock = INVALID_SOCKET_VAL;
    }
}

// ─── TcpClient ────────────────────────────────────────────────────────────────
TcpClient::TcpClient() { InitNetwork(); }
TcpClient::~TcpClient() { Disconnect(); }

bool TcpClient::Connect(const std::string& host, uint16_t port) {
    m_Sock = socket(AF_INET, SOCK_STREAM, 0);
    if (m_Sock == INVALID_SOCKET_VAL) return false;

    hostent* he = gethostbyname(host.c_str());
    if (!he) { 
        CLOSE_SOCKET(m_Sock); m_Sock = INVALID_SOCKET_VAL; 
        return false; 
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr = *(in_addr*)he->h_addr;

    if (connect(m_Sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR_VAL) {
        CLOSE_SOCKET(m_Sock);
        m_Sock = INVALID_SOCKET_VAL;
        return false;
    }

    int nodelay = 1;
    setsockopt(m_Sock, IPPROTO_TCP, TCP_NODELAY, (const char*)&nodelay, sizeof(nodelay));

    m_Connected = true;
    m_RecvThread = std::thread(&TcpClient::ReceiveLoop, this);
    return true;
}

void TcpClient::Disconnect() {
    m_Connected = false;
    if (m_Sock != INVALID_SOCKET_VAL) {
        CLOSE_SOCKET(m_Sock);
        m_Sock = INVALID_SOCKET_VAL;
    }
    if (m_RecvThread.joinable()) m_RecvThread.join();
}

bool TcpClient::SendRaw(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lk(m_SendMutex);
    if (!m_Connected || m_Sock == INVALID_SOCKET_VAL) return false;
    int n = send(m_Sock, (const char*)data.data(), (int)data.size(), 0);
    return n != SOCKET_ERROR_VAL;
}

void TcpClient::ReceiveLoop() {
    std::vector<uint8_t> buf(65536), msgBuf;
    size_t readPos = 0;
    while (m_Connected) {
        int n = recv(m_Sock, (char*)buf.data(), (int)buf.size(), 0);
        if (n <= 0) break;
        msgBuf.insert(msgBuf.end(), buf.begin(), buf.begin() + n);
        ProcessIncoming(msgBuf, readPos, m_Callback);
    }
    m_Connected = false;
    if (m_Callback) m_Callback(shared::MessageType::Disconnect, {});
}

}}} // namespace gupt::core::network
