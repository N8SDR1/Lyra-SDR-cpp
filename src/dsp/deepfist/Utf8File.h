// Lyra-cpp — open files whose path is UTF-8.
//
// Plain fopen() on Windows reads a path in the PC's own code page, so a
// folder such as C:\Users\José fails when the path came from Qt as UTF-8.

#pragma once

#include <cstdio>
#include <filesystem>
#include <string>

namespace lyra::dsp {

inline std::filesystem::path utf8Path(const std::string& utf8) {
    return std::filesystem::path(
        std::u8string(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size()));
}

inline FILE* fopenUtf8(const std::string& utf8, const char* mode) {
#ifdef _WIN32
    FILE* f = nullptr;
    const std::wstring m(mode, mode + std::char_traits<char>::length(mode));
    return _wfopen_s(&f, utf8Path(utf8).c_str(), m.c_str()) == 0 ? f : nullptr;
#else
    return std::fopen(utf8.c_str(), mode);
#endif
}

}  // namespace lyra::dsp
