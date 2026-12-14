#pragma once
#include <filesystem>

namespace veng
{
    bool streq(gsl::czstring s1, gsl::czstring s2);
    std::vector<uint8_t> ReadFile(const std::filesystem::path& shaderPath);
}