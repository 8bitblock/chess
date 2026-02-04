#pragma once
#include <string>
#include <functional>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <winsock2.h>
#include <ws2tcpip.h>

// Undefine Windows macros that conflict with Raylib
#undef DrawText
#undef DrawTextA
#undef DrawTextW
#undef Rectangle
#undef CloseWindow
#undef ShowCursor
#undef PlaySound
#undef LoadImage
#undef DrawTextEx

// Windows specific typedefs
typedef SOCKET SocketHandle;
typedef int socklen_t;
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <netdb.h>
#include <errno.h>
// Linux specific typedefs
typedef int SocketHandle;
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    // Starts listening on port. Returns lobby code.
    bool Host(int port, std::string& outLobbyCode);
    
    // Connects to host via code.
    bool Join(const std::string& lobbyCode);
    
    // Should be called every frame
    void Update();
    
    void SendMove(const std::string& moveStr);
    
    bool IsConnected() const { return connected; }
    bool IsHosting() const { return isHost; }

    std::function<void(std::string)> OnMoveReceived;
    std::function<void(bool)> OnConnect; // Called when connection is established (for joiner or host)

private:
    SocketHandle listenSock; // Only for host
    SocketHandle connSock;   // The active connection
    
    bool connected;
    bool isHost;
    
    std::string GetLocalIP();
    void CloseSocket(SocketHandle& s);
    bool SetNonBlocking(SocketHandle s);
};
