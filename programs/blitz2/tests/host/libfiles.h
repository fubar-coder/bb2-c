// libfiles.h - the library files of the build for the host tests of
// src/libhdr.c and src/libcode.c: the files named by an environment
// variable (a CMake list; a directory stands for every file below it
// named acidlibs, deflibs, *.big or *.obj), each split into its library
// images (a BigLib: length-prefixed images up to a length 0; a userlib
// file: one image).
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace libfiles {

using bytes = std::vector<uint8_t>;

inline uint16_t be16(const uint8_t *p)
{
    return (uint16_t)(p[0] << 8 | p[1]);
}

inline uint32_t be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

inline void put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

inline void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

inline bytes readfile(const std::string &path)
{
    std::ifstream in(path, std::ios::binary);
    return bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// the files of the variable var; empty when it is not set
inline std::vector<std::string> files(const char *var)
{
    std::vector<std::string> out;
    const char *v = std::getenv(var);
    std::string s = v ? v : "";
    size_t a = 0;

    while (a < s.size()) {
        size_t b = s.find(';', a);
        if (b == std::string::npos)
            b = s.size();
        std::string p = s.substr(a, b - a);
        a = b + 1;
        if (p.empty())
            continue;
        if (std::filesystem::is_directory(p)) {
            std::vector<std::string> found;
            for (const auto &e : std::filesystem::recursive_directory_iterator(p)) {
                if (!e.is_regular_file())
                    continue;
                std::string n = e.path().filename().string();
                std::string x = e.path().extension().string();
                if (n == "acidlibs" || n == "deflibs" || x == ".big" || x == ".obj")
                    found.push_back(e.path().string());
            }
            std::sort(found.begin(), found.end());
            out.insert(out.end(), found.begin(), found.end());
        } else {
            out.push_back(p);
        }
    }
    return out;
}

// the library images of a file; false for a BigLib whose lengths run past
// its end
inline bool images(const bytes &f, std::vector<bytes> &out)
{
    size_t p = 0;

    if (f.size() >= 4 && be32(f.data()) == 0x3f3) {
        out.push_back(f);
        return true;
    }
    for (;;) {
        if (f.size() - p < 4)
            return false;
        uint32_t len = be32(f.data() + p);
        p += 4;
        if (!len)
            return true;
        if (f.size() - p < len)
            return false;
        out.emplace_back(f.begin() + (long)p, f.begin() + (long)(p + len));
        p += len;
    }
}

} // namespace libfiles
