#include "SignalClient.h"
#include "SocketUtils.h"
#include <iostream>
#include <string>
#include <sstream>

namespace gupt { namespace core { namespace network {

// ─── Minimal JSON field extractor ─────────────────────────────────────────────
static std::string JsonGet(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\":";
    auto pos = json.find(needle);
    if (pos == std::string::npos) return {};
    pos += needle.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == ':')) ++pos;
    if (pos >= json.size()) return {};

    if (json[pos] == '"') {
        ++pos;
        auto end = json.find('"', pos);
        return end == std::string::npos ? "" : json.substr(pos, end - pos);
    } else {
        auto end = json.find_first_of(",}\r\n ", pos);
        return json.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
    }
}

// ─── Simple HTTP GET via Native Sockets ───────────────────────────────────────
static std::string HttpGet(const std::string& host, int port, const std::string& path) {
    InitNetwork();
    socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET_VAL) return {};

    hostent* he = gethostbyname(host.c_str());
    if (!he) { CLOSE_SOCKET(s); return {}; }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr = *(in_addr*)he->h_addr;

    if (connect(s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR_VAL) {
        CLOSE_SOCKET(s); return {};
    }

    std::stringstream request;
    request << "GET " << path << " HTTP/1.1\r\n";
    request << "Host: " << host << "\r\n";
    request << "Connection: close\r\n\r\n";

    std::string reqStr = request.str();
    send(s, reqStr.c_str(), (int)reqStr.size(), 0);

    std::string response;
    char buf[4096];
    int n;
    while ((n = recv(s, buf, sizeof(buf), 0)) > 0) {
        response.append(buf, n);
    }
    CLOSE_SOCKET(s);

    auto bodyPos = response.find("\r\n\r\n");
    if (bodyPos != std::string::npos) return response.substr(bodyPos + 4);
    return response;
}

// ─── SignalClient::RegisterHost ───────────────────────────────────────────────
std::string SignalClient::RegisterHost(const std::string& signalHost,
                                       int signalPort,
                                       int dataPort) {
    std::string response = HttpGet(signalHost, signalPort, 
        "/register?data_port=" + std::to_string(dataPort));
    std::cerr << "[Signal] Register response: " << response << "\n";
    return JsonGet(response, "sessionId");
}

// ─── SignalClient::JoinSession ────────────────────────────────────────────────
JoinResult SignalClient::JoinSession(const std::string& signalHost,
                                     int signalPort,
                                     const std::string& sessionId) {
    JoinResult out;
    std::string response = HttpGet(signalHost, signalPort, "/join?id=" + sessionId);
    std::cerr << "[Signal] Join response: " << response << "\n";

    if (response.empty() || response.find("error") != std::string::npos) {
        out.error = JsonGet(response, "error");
        if (out.error.empty()) out.error = "Failed to connect to signal server";
        return out;
    }

    out.success  = true;
    out.hostIp   = JsonGet(response, "hostIp");
    std::string portStr = JsonGet(response, "hostPort");
    out.hostPort = portStr.empty() ? 8080 : std::stoi(portStr);
    
    return out;
}

}}} // namespace

