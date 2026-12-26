#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace zszm {

// 可执行文件所在目录
std::filesystem::path GetExeDir();

// 定位资源：依次在 <exe>/assets、<exe>/../assets、<cwd>/assets 下查找
std::filesystem::path ResolveAsset(const std::string& relativePath);

// 读取整个文件（Windows 下用宽字符路径，支持中文目录）
bool ReadFileBytes(const std::filesystem::path& path, std::vector<unsigned char>& out);

// 控制台按 UTF-8 输出（Windows 下设置代码页；其他平台无操作）
void EnableUtf8Console();

}  // namespace zszm