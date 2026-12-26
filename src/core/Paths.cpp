#include "core/Paths.h"

#include <cstdio>
#include <iterator>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace zszm {

namespace fs = std::filesystem;

fs::path GetExeDir() {
#ifdef _WIN32
    wchar_t buffer[MAX_PATH * 4];
    const DWORD len = GetModuleFileNameW(nullptr, buffer, static_cast<DWORD>(std::size(buffer)));
    if (len > 0 && len < std::size(buffer)) {
        return fs::path(buffer, buffer + len).parent_path();
    }
#endif
    return fs::current_path();
}

fs::path ResolveAsset(const std::string& relativePath) {
    const fs::path rel = fs::path("assets") / fs::path(relativePath);
    const fs::path exeDir = GetExeDir();

    std::error_code ec;
    const fs::path candidates[] = {
        exeDir / rel,
        exeDir / ".." / rel,
        fs::current_path(ec) / rel,
    };
    for (const fs::path& candidate : candidates) {
        if (fs::exists(candidate, ec)) {
            fs::path normalized = fs::weakly_canonical(candidate, ec);
            return ec ? candidate : normalized;
        }
    }
    return (exeDir / rel).lexically_normal();
}

void EnableUtf8Console() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);  // 控制台按 UTF-8 输出
#endif
}

bool ReadFileBytes(const fs::path& path, std::vector<unsigned char>& out) {
    out.clear();
#ifdef _WIN32
    std::FILE* file = _wfopen(path.c_str(), L"rb");
#else
    std::FILE* file = std::fopen(path.c_str(), "rb");
#endif
    if (file == nullptr) return false;

    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (size <= 0) {
        std::fclose(file);
        return false;
    }

    out.resize(static_cast<size_t>(size));
    const size_t read = std::fread(out.data(), 1, out.size(), file);
    std::fclose(file);
    if (read != out.size()) {
        out.clear();
        return false;
    }
    return true;
}

}  // namespace zszm