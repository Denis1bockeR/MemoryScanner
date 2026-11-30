#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "platform/IProcessMemory.h"
#include "platform/IProcessEnumerator.h"
#include "engine/ScanEngine.h"
#include "session/ScanSession.h"
#include "protocol/protocol.hpp"
#include "net/ProtocolServer.h"

struct State 
{
    std::unique_ptr<core::IProcessMemory>     memory;
    std::unique_ptr<core::IProcessEnumerator> enumerator;
    core::ScanEngine                          engine;
    core::ScanSession                         current;
    std::atomic<bool>                         cancelFlag{false};
};

core::ValueType parseType(const std::string& s) 
{
    if (s == "int8")   return core::ValueType::Int8;
    if (s == "int16")  return core::ValueType::Int16;
    if (s == "int32")  return core::ValueType::Int32;
    if (s == "int64")  return core::ValueType::Int64;
    if (s == "float")  return core::ValueType::Float;
    if (s == "double") return core::ValueType::Double;
    if (s == "string") return core::ValueType::String;
    if (s == "bytes")  return core::ValueType::Bytes;
    return core::ValueType::Int32;
}

core::ScanCompare parseCompare(const std::string& s) 
{
    if (s == "eq")  return core::ScanCompare::Equal;
    if (s == "ne")  return core::ScanCompare::NotEqual;
    if (s == "gt")  return core::ScanCompare::Greater;
    if (s == "lt")  return core::ScanCompare::Less;
    if (s == "inc") return core::ScanCompare::Increased;
    if (s == "dec") return core::ScanCompare::Decreased;
    if (s == "chg") return core::ScanCompare::Changed;
    if (s == "unc") return core::ScanCompare::Unchanged;
    return core::ScanCompare::Equal;
}

core::ScanValue parseValue(core::ValueType type, const std::string& s) 
{
    switch (type) {
    case core::ValueType::Float:
    case core::ValueType::Double:
        return core::ScanValue::makeNumber(type, std::stod(s));
    case core::ValueType::String:
        return core::ScanValue::makeString(s);
    case core::ValueType::Bytes:
    {
        std::vector<uint8_t> bytes;
        for (size_t i = 0; i + 1 < s.size(); i += 2) 
        {
            bytes.push_back(static_cast<uint8_t>(
                std::strtoul(s.substr(i, 2).c_str(), nullptr, 16)));
        }
        return core::ScanValue::makeBytes(std::move(bytes));
    }
    default:
        return core::ScanValue::makeNumber(type, std::stoll(s));
    }
}

std::string handleCommand(State& st, const std::string& line) 
{
    auto cmd = proto::parseLine(line);
    const auto& v = cmd.verb;

    if (v == "PING")  return "OK pong\n";
    if (v == "QUIT")  return "OK bye\n";

    if (v == "LIST") 
    {
        std::string out = "OK\n";
        for (const auto& p : st.enumerator->list()) 
        {
            out += std::to_string(p.pid) + " " +
                (p.is64bit ? "64" : "32") + " " + p.name + "\n";
        }
        out += "END\n";
        return out;
    }

    if (v == "ATTACH") 
    {
        if (cmd.args.size() < 1) return proto::err("ATTACH needs pid");
        uint32_t pid = static_cast<uint32_t>(std::stoul(cmd.args[0]));
        if (!st.memory->attach(pid))
            return proto::err("attach failed");
        st.engine.setMemory(st.memory.get());
        st.current.clear();
        return proto::okWith(std::to_string(pid));
    }

    if (v == "DETACH") 
    {
        st.engine.setMemory(nullptr);
        st.memory->detach();
        st.current.clear();
        return proto::ok();
    }

    if (v == "SCAN_FIRST") 
    {
        if (!st.memory->isAttached()) return proto::err("not attached");
        if (cmd.args.size() < 2) return proto::err("SCAN_FIRST <type> <value>");
        auto type = parseType(cmd.args[0]);
        auto value = parseValue(type, cmd.args[1]);

        st.engine.resetCancel();
        st.engine.setProgressCallback(nullptr); // прогресс не шлём синхронно
        auto session = st.engine.startFirstScan(value);
        st.current = session;

        std::string out = proto::result(session.results.size());
        for (const auto& r : session.results)
            out += proto::row(r.m_address, r.m_previousValue);
        out += proto::end();
        return out;
    }

    if (v == "SCAN_NEXT") 
    {
        if (!st.memory->isAttached()) return proto::err("not attached");
        if (cmd.args.size() < 2) return proto::err("SCAN_NEXT <cmp> <value>");
        auto cmp = parseCompare(cmd.args[0]);
        auto type = st.current.type;
        auto value = parseValue(type, cmd.args[1]);

        st.engine.resetCancel();
        auto session = st.engine.refine(st.current, cmp, value);
        st.current = session;

        std::string out = proto::result(session.results.size());
        for (const auto& r : session.results)
            out += proto::row(r.m_address, r.m_previousValue);
        out += proto::end();
        return out;
    }

    if (v == "CANCEL") 
    {
        st.engine.cancel();
        return proto::ok();
    }

    if (v == "WRITE") 
    {
        if (!st.memory->isAttached()) return proto::err("not attached");
        if (cmd.args.size() < 3) return proto::err("WRITE <addr_hex> <type> <value>");
        uintptr_t addr = static_cast<uintptr_t>(
            std::strtoull(cmd.args[0].c_str(), nullptr, 16));
        auto type = parseType(cmd.args[1]);
        auto value = parseValue(type, cmd.args[2]);
        auto bytes = value.toBytes();
        if (!st.memory->write(addr, bytes.data(), bytes.size()))
            return proto::err("write failed");
        return proto::ok();
    }

    return proto::err("unknown command: " + v);
}

int main(int argc, char** argv) 
{
    uint16_t port = 5000;

    for (int i = 1; i < argc; ++i) 
    {
        if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) 
        {
            port = static_cast<uint16_t>(std::atoi(argv[++i]));
        }
    }

    State st;
    st.memory = core::IProcessMemory::create();
    st.enumerator = core::IProcessEnumerator::create();
    if (!st.memory || !st.enumerator) 
    {
        std::cerr << "[scanner] failed to create platform objects\n";
        return 1;
    }

    net::ProtocolServer server;
    if (!server.start(port, [&st](const std::string& line) 
        {
        return handleCommand(st, line);
        })) 
    {
        std::cerr << "[scanner] failed to start server on port " << port << "\n";
        return 1;
    }

    std::cerr << "[scanner] ready. Commands: LIST, ATTACH, SCAN_FIRST, "
        "SCAN_NEXT, CANCEL, WRITE, DETACH, QUIT\n";

    std::string dummy;
    std::getline(std::cin, dummy);

    server.stop();
    return 0;
}