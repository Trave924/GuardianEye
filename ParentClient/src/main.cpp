#include <iostream>

#include <WinSock2.h>
#include <WS2tcpip.h>
#pragma comment(lib,"ws2_32.lib")

#include <thread>
#include <set>


class LanDiscovery {
    WSADATA wsaData{};
    SOCKET foundSocket = INVALID_SOCKET;
    sockaddr_in localAddr{};
    sockaddr_in broadcastAddr{};
    std::string message = "FIND_CHILD";
    bool winsockStarted = false;

    std::set<std::string> ips;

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
            throw std::runtime_error("socket failed");
        }

        localAddr.sin_family = AF_INET;
        localAddr.sin_port = htons(50992);
        localAddr.sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(foundSocket,
            reinterpret_cast<sockaddr*>(&localAddr),
            sizeof(localAddr)) == SOCKET_ERROR) {
            cleanup();
            throw std::runtime_error("bind failed");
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

        int sent = sendto(foundSocket, message.c_str(), static_cast<int>(message.size()), 0, reinterpret_cast<sockaddr*>(&broadcastAddr), sizeof(broadcastAddr));

        if (sent == SOCKET_ERROR) {
            cleanup();
            throw std::runtime_error("sendto failed");
        }
    }

    void Search() {
        while (true) {
            char buffer[1025];

            sockaddr_in senderAddr{};
            int senderLen = sizeof(senderAddr);
            int sent = sendto(foundSocket, message.c_str(), static_cast<int>(message.size()), 0, reinterpret_cast<sockaddr*>(&broadcastAddr), sizeof(broadcastAddr));

            if (sent == SOCKET_ERROR) {
                cleanup();
                throw std::runtime_error("sendto failed");
            }

            int received = recvfrom(
                foundSocket,
                buffer,
                1024,
                0,
                reinterpret_cast<sockaddr*>(&senderAddr),
                &senderLen
            );

            if (received == SOCKET_ERROR) {
                int error = WSAGetLastError();

                if (error == WSAETIMEDOUT) 
                    continue;
                


                std::cerr << "recvfrom error: " << error << '\n';
                break;
            }

            buffer[received] = '\0';

            char ip[INET_ADDRSTRLEN]{};
            inet_ntop(AF_INET, &senderAddr.sin_addr,ip, sizeof(ip));

            std::string response(buffer, received);

            

            if (response == "CHILD_HERE") {
                std::string url = "http://" + std::string(ip) + ":50990";
                ips.insert(url);
            }

            static int urlsCount = 0;
            if (ips.size() > urlsCount) {
                std::cout << "Found New Client : pick number" << std::endl;
                int i = 0;
                for (auto& url : ips) {
                    std::cout << i << ": " << url << std::endl;
                    i++;
                }
                i = 0;
                int answer = 0;
                std::cin >> answer;
                if (answer < 0 || answer >= ips.size()) {
                    std::cout << "pick valid number" << std::endl;
                    continue;
                }
                for (auto& ip : ips) {
                    if (i == answer) {
                        std::string url = ip;

                        ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                        break;
                    }
                    i++;
                }
                urlsCount = ips.size();
                
            }
        }
    }

    ~LanDiscovery() {
        cleanup();
    } 
};

int main() {
    LanDiscovery lanDiscovery;
    lanDiscovery.Search();
    try {
        
    }
    catch (std::exception& e) {
        std::cout << e.what() << std::endl;
    }

	return 0;
}