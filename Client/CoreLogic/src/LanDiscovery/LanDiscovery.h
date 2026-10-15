#pragma once
#include <pch.h>
#include <Config/config.h>

class LanDiscovery {
    WSADATA wsaData{};
    SOCKET foundSocket = INVALID_SOCKET;
    sockaddr_in localAddr{};
    sockaddr_in broadcastAddr{};
    std::string message = "FIND_PARENT";
    bool winsockStarted = false;

    void cleanup() {
        if (foundSocket != INVALID_SOCKET) {
            closesocket(foundSocket);
            foundSocket = INVALID_SOCKET;
        }

        if (winsockStarted) {
            WSACleanup();
            winsockStarted = false;
        }
    }

public:
    LanDiscovery() {
        int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (result != 0)
            throw std::runtime_error("WSAStartup failed");

        winsockStarted = true;

        foundSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (foundSocket == INVALID_SOCKET) {
            cleanup();
            throw std::runtime_error("socket failed" );
        }

        localAddr.sin_family = AF_INET;
        localAddr.sin_port = htons(50991);
        localAddr.sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(foundSocket,reinterpret_cast<sockaddr*>(&localAddr),sizeof(localAddr)) == SOCKET_ERROR) {
            int error = WSAGetLastError();
            cleanup();
            throw std::runtime_error("bind failed" + std::to_string(error));
        }

        BOOL enabled = TRUE;
        if (setsockopt(foundSocket, SOL_SOCKET, SO_BROADCAST,
            reinterpret_cast<const char*>(&enabled),
            sizeof(enabled)) == SOCKET_ERROR) {
            cleanup();
            throw std::runtime_error("setsockopt failed");
        }

        DWORD timeout = 500;
        if (setsockopt(foundSocket, SOL_SOCKET, SO_RCVTIMEO,
            reinterpret_cast<const char*>(&timeout),
            sizeof(timeout)) == SOCKET_ERROR) {
            cleanup();
            throw std::runtime_error("receive timeout setup failed");
        }

        broadcastAddr.sin_family = AF_INET;
        broadcastAddr.sin_port = htons(50991);

        if (inet_pton(AF_INET, "192.168.1.255",
            &broadcastAddr.sin_addr) != 1) {
            cleanup();
            throw std::runtime_error("Invalid broadcast address");
        }

    }

    void Search()
    {
        while (config::isRunning.load())
        {
            char buffer[1024];
            sockaddr_in senderAddr{};
            int senderLen = sizeof(senderAddr);

            int received = recvfrom(foundSocket, buffer, sizeof(buffer), 0, reinterpret_cast<sockaddr*>(&senderAddr), &senderLen);

            if (received == SOCKET_ERROR)
            {
                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT)
                    continue;

                std::cerr << "recvfrom error: " << error << '\n';
                break;
            }

            std::string request(buffer, received);
            if (request == "FIND_CHILD")
            {
                const char* response = "CHILD_HERE";
                sendto(foundSocket, response, static_cast<int>(strlen(response)), 0, reinterpret_cast<sockaddr*>(&senderAddr), senderLen);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        
    }

    ~LanDiscovery() {
        cleanup();
    }
};