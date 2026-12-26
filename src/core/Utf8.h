#pragma once

#include <string_view>
#include <vector>

namespace zszm {

// 将 UTF-8 文本解码为 Unicode 码点序列（非法字节被跳过）
std::vector<int> Utf8ToCodepoints(std::string_view text);

}  // namespace zszm