#pragma once

#include <string>
#include <sstream>
#include <vector>
#include <cstdint>

namespace proto 
{
    inline std::string typeName(int t);   // core::ValueType
    inline std::string compareName(int c); // core::ScanCompare

    struct Command 
    {
        std::string               verb;
        std::vector<std::string>  args;
    };

    inline Command parseLine(const std::string& line) 
    {
        Command cmd;
        std::istringstream iss(line);
        iss >> cmd.verb;
        std::string a;
        while (iss >> a) cmd.args.push_back(a);
        return cmd;
    }

    inline std::string ok() { return "OK\n"; }
    inline std::string okWith(const std::string& p) { return "OK " + p + "\n"; }
    inline std::string err(const std::string& m) { return "ERR " + m + "\n"; }
    inline std::string progress(int p, size_t f) 
    {
        return "PROGRESS " + std::to_string(p) + " " + std::to_string(f) + "\n";
    }
    inline std::string result(size_t n) { return "RESULT " + std::to_string(n) + "\n"; }
    inline std::string row(uintptr_t addr, const std::vector<uint8_t>& bytes) 
    {
        static const char* hex = "0123456789abcdef";
        std::string s = "ROW ";
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%llx", (unsigned long long)addr);
        s += buf;
        s += ' ';
        for (uint8_t b : bytes) { s += hex[b >> 4]; s += hex[b & 0xF]; }
        s += '\n';
        return s;
    }
    inline std::string end() { return "END\n"; }

}