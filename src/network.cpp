#include "network.h"
#include "utils.h"
#include <iostream>
#include <cstring>
#ifndef _WIN32
#include <netinet/tcp.h>
#endif

NetworkManager::NetworkManager() : listenSock(INVALID_SOCKET), connSock(INVALID_SOCKET), connected(false), isHost(false) {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

NetworkManager::~NetworkManager() {
    CloseSocket(listenSock);
    CloseSocket(connSock);
#ifdef _WIN32
    WSACleanup();
#endif
}

void NetworkManager::CloseSocket(SocketHandle& s) {
    if (s != INVALID_SOCKET) {
#ifdef _WIN32
        closesocket(s);
#else
        close(s);
#endif
        s = INVALID_SOCKET;
    }
}

bool NetworkManager::SetNonBlocking(SocketHandle s) {
#ifdef _WIN32
    u_long mode = 1;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags == -1) return false;
    return fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

std::string NetworkManager::GetLocalIP() {
    SocketHandle sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) return "127.0.0.1";

    sockaddr_in serv;
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = inet_addr("8.8.8.8"); // Google DNS
    serv.sin_port = htons(53);

    std::string ip = "127.0.0.1";
    if (connect(sock, (const sockaddr*)&serv, sizeof(serv)) != SOCKET_ERROR) {
        sockaddr_in name;
        socklen_t namelen = sizeof(name);
        if (getsockname(sock, (sockaddr*)&name, &namelen) != SOCKET_ERROR) {
            ip = inet_ntoa(name.sin_addr);
        }
    }
    
    CloseSocket(sock);
    return ip;
}

bool NetworkManager::Host(int port, std::string& outLobbyCode) {
    listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock == INVALID_SOCKET) return false;

    // Allow address reuse
    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(listenSock, (const sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        CloseSocket(listenSock);
        return false;
    }

    if (listen(listenSock, 1) == SOCKET_ERROR) {
        CloseSocket(listenSock);
        return false;
    }

    SetNonBlocking(listenSock);
    isHost = true;
    connected = false;
    
    std::string ip = GetLocalIP();
    outLobbyCode = LobbyCodec::Encode(ip, port);
    std::cout << "Hosting on " << ip << ":" << port << " Code: " << outLobbyCode << std::endl;
    
    return true;
}

bool NetworkManager::Join(const std::string& lobbyCode) {
    std::string ip;
    int port;
    if (!LobbyCodec::Decode(lobbyCode, ip, port)) return false;
    
    connSock = socket(AF_INET, SOCK_STREAM, 0);
    if (connSock == INVALID_SOCKET) return false;
    
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr(ip.c_str());
    addr.sin_port = htons(port);
    
    std::cout << "Connecting to " << ip << ":" << port << "..." << std::endl;
    
    if (connect(connSock, (const sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        CloseSocket(connSock);
        return false;
    }
    
    int one = 1;
    setsockopt(connSock, IPPROTO_TCP, TCP_NODELAY, (char*)&one, sizeof(one));

    SetNonBlocking(connSock);
    connected = true;
    isHost = false;
    if (OnConnect) OnConnect(true);
    
    return true;
}

void NetworkManager::Update() {
    if (isHost && !connected) {
        // Accept incoming
        sockaddr_in clientAddr;
        socklen_t len = sizeof(clientAddr);
        SocketHandle client = accept(listenSock, (sockaddr*)&clientAddr, &len);
        if (client != INVALID_SOCKET) {
            std::cout << "Client connected!" << std::endl;
            connSock = client;
            connected = true;
            
            int one = 1;
            setsockopt(connSock, IPPROTO_TCP, TCP_NODELAY, (char*)&one, sizeof(one));
            
            SetNonBlocking(connSock);
            // Close listener to stop others from joining? Or keep it open?
            // For P2P 1v1, we can close listener or ignore future connects.
            // CloseSocket(listenSock); 
            if (OnConnect) OnConnect(true);
        }
    }
    
    if (connected) {
        char buffer[1024];
        int bytes = recv(connSock, buffer, sizeof(buffer) - 1, 0);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            std::string data(buffer);
            // Handle packet (simple protocol: Just the move string)
            if (OnMoveReceived) OnMoveReceived(data);
        } else if (bytes == 0) {
            // Disconnected
            connected = false;
            CloseSocket(connSock);
            std::cout << "Disconnected." << std::endl;
            if (OnConnect) OnConnect(false);
        } else {
            // Error (EWOULDBLOCK / EAGAIN is fine)
#ifdef _WIN32
            int err = WSAGetLastError();
            if (err != WSAEWOULDBLOCK) {
                std::cerr << "Recv Error: " << err << std::endl;
            }
#else
            if (errno != EWOULDBLOCK && errno != EAGAIN) {
                std::cerr << "Recv Error: " << errno << std::endl;
            }
#endif
        }
    }
}

void NetworkManager::SendMove(const std::string& moveStr) {
    if (!connected) return;
    int res = send(connSock, moveStr.c_str(), moveStr.length(), 0);
    if (res < 0) {
        std::cerr << "Send Error: " << errno << std::endl;
    } else {
        std::cout << "Sent " << res << " bytes" << std::endl;
    }
}
