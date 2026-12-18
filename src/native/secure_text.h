#pragma once

#include <string>
#include <windows.h>

namespace maya_native
{
template <class Char>
inline void SecureErase(std::basic_string<Char> &value) noexcept
{
    if (!value.empty()) SecureZeroMemory(value.data(), value.size() * sizeof(Char));
}
}
