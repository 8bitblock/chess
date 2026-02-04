#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <sstream>
#include <algorithm>

// Simple Base36 encoding/decoding for Lobby Codes
class LobbyCodec {
public:
    static std::string Encode(const std::string& ip, int port) {
        // Parse IP
        int a, b, c, d;
        char dot;
        std::stringstream ss(ip);
        ss >> a >> dot >> b >> dot >> c >> dot >> d;
        
        uint64_t val = 0;
        val |= (uint64_t)a << 40;
        val |= (uint64_t)b << 32;
        val |= (uint64_t)c << 24;
        val |= (uint64_t)d << 16;
        val |= (uint64_t)port;
        
        return ToBase36(val);
    }
    
    static bool Decode(const std::string& code, std::string& outIp, int& outPort) {
        uint64_t val = FromBase36(code);
        
        int a = (val >> 40) & 0xFF;
        int b = (val >> 32) & 0xFF;
        int c = (val >> 24) & 0xFF;
        int d = (val >> 16) & 0xFF;
        int port = val & 0xFFFF;
        
        std::stringstream ss;
        ss << a << "." << b << "." << c << "." << d;
        outIp = ss.str();
        outPort = port;
        return true;
    }

private:
    static std::string ToBase36(uint64_t val) {
        if (val == 0) return "0";
        std::string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        std::string res;
        while (val > 0) {
            res += chars[val % 36];
            val /= 36;
        }
        std::reverse(res.begin(), res.end());
        return res;
    }
    
    static uint64_t FromBase36(const std::string& str) {
        std::string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        uint64_t val = 0;
        for (char c : str) {
            size_t idx = chars.find(toupper(c));
            if (idx == std::string::npos) return 0;
            val = val * 36 + idx;
        }
        return val;
    }
};
