#pragma once
#include <string>

namespace gupt {
namespace core {
namespace network {

// ─── SignalClient ─────────────────────────────────────────────────────────────
// Talks to the Node.js signal server (plain TCP, newline-delimited JSON).
// Used ONLY during connection setup — dropped once the data TCP link is up.
//
// Signal server protocol (port 9000):
//   Host sends:   {"type":"register","data_port":8080}
//   Server reply: {"type":"registered","session_id":"AB3F92XZ"}
//
//   Client sends: {"type":"join","session_id":"AB3F92XZ"}
//   Server reply: {"type":"joined","host_ip":"x.x.x.x","host_port":8080}
//   OR:           {"type":"error","message":"Session not found"}

struct JoinResult {
    bool        success  = false;
    std::string hostIp;
    int         hostPort = 8080;
    std::string error;
};

class SignalClient {
public:
    // Host: register with signal server, receive session ID
    // Returns "" on failure.
    static std::string RegisterHost(const std::string& signalHost,
                                    int signalPort,
                                    int dataPort);

    // Client: join an existing session, receive host IP + port
    static JoinResult JoinSession(const std::string& signalHost,
                                  int signalPort,
                                  const std::string& sessionId);
};

} // namespace network
} // namespace core
} // namespace gupt
