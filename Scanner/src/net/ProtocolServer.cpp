#include <winsock2.h>
#include <WS2tcpip.h>
#include <cstring>
#include <iostream>

#include "ProtocolServer.h"

namespace net 
{
    ProtocolServer::~ProtocolServer() { stop(); }

    bool ProtocolServer::start(uint16_t port, LineHandler handler) 
    {
        m_handler = std::move(handler);

        m_listenFd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (m_listenFd < 0) {
            std::cerr << "[server] socket() failed\n";
            return false;
        }

        int opt = 1;
        ::setsockopt(m_listenFd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(opt), sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(port);

        if (::bind(m_listenFd, (sockaddr*)&addr, sizeof(addr)) < 0) 
        {
            std::cerr << "[server] bind() failed: " << std::strerror(errno) << "\n";
            ::closesocket(m_listenFd);
            m_listenFd = -1;
            return false;
        }
        if (::listen(m_listenFd, 4) < 0) 
        {
            std::cerr << "[server] listen() failed\n";
            ::closesocket(m_listenFd);
            m_listenFd = -1;
            return false;
        }

        m_running.store(true);
        m_acceptThread = std::thread(&ProtocolServer::acceptLoop, this);
        std::cerr << "[server] listening on 127.0.0.1:" << port << "\n";
        return true;
    }

    void ProtocolServer::stop() 
    {
        if (!m_running.exchange(false)) return;
        if (m_listenFd >= 0) 
        {
            ::shutdown(m_listenFd, SD_BOTH);
            ::closesocket(m_listenFd);
            m_listenFd = -1;
        }
        if (m_acceptThread.joinable()) m_acceptThread.join();
    }

    void ProtocolServer::acceptLoop() 
    {
        while (m_running.load()) 
        {
            sockaddr_in cli{};
            socklen_t clen = sizeof(cli);
            int fd = ::accept(m_listenFd, (sockaddr*)&cli, &clen);
            if (fd < 0) 
            {
                if (!m_running.load()) break;
                continue;
            }
            std::cerr << "[server] client connected\n";

            clientLoop(fd);
            ::closesocket(fd);
            std::cerr << "[server] client disconnected\n";
        }
    }

    void ProtocolServer::clientLoop(int clientFd) 
    {
        std::string buf;
        char chunk[1024];

        while (m_running.load()) 
        {
            size_t n = ::recv(clientFd, chunk, sizeof(chunk), 0);
            if (n <= 0) break;
            buf.append(chunk, static_cast<size_t>(n));

            size_t pos;
            while ((pos = buf.find('\n')) != std::string::npos) 
            {
                std::string line = buf.substr(0, pos);
                buf.erase(0, pos + 1);

                std::string response = m_handler(line);
                if (!response.empty()) 
                {
                    ::send(clientFd, response.data(), response.size(), 0);
                }
                if (line == "QUIT" || line.rfind("QUIT ", 0) == 0)
                    return;
            }
        }
    }
}