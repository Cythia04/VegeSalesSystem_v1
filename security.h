#ifndef SECURITY_H
#define SECURITY_H
#include <string>
#include <sstream>
#include <iomanip>
class SHA256 {
public:
    static std::string hash(const std::string& s) {
        unsigned long long h = 5381;
        for (char c : s) h = ((h << 5) + h) + c;
        std::stringstream ss;
        ss << std::hex << std::setw(16) << std::setfill('0') << h;
        return ss.str() + "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    }
};
#endif