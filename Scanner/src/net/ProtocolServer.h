#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <thread>

namespace net 
{
    class ProtocolServer 
    {
    public:
        using LineHandler = std::function<std::string(const std::string&)>;

        ProtocolServer() = default;
        ~ProtocolServer();

        bool start(uint16_t port, LineHandler handler);
        void stop();

        bool isRunning() const { return m_running.load(); }

    private:
        void acceptLoop();
        void clientLoop(int clientFd);

        LineHandler             m_handler;
        std::atomic<bool>       m_running{false};
        int                     m_listenFd = -1;
        std::thread             m_acceptThread;
    };
}