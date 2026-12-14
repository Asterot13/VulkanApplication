#include "utilities.h"
#include "precomp.h"
#include <gsl/zstring>
#include <fstream>

namespace veng
{
    bool streq(gsl::czstring s1, gsl::czstring s2)
    {
        return std::strcmp(s1, s2) == 0;
    }

    std::vector<uint8_t> ReadFile(const std::filesystem::path& shaderPath)
    {
        if (!std::filesystem::exists(shaderPath))
        {
            return {};
        }
        
        if (!std::filesystem::is_regular_file(shaderPath))
        {
            return {};
        }
        
        std::ifstream file(shaderPath, std::ios::binary);
        if (!file.is_open())
        {
            return {};
        }
        
        const uint32_t size = std::filesystem::file_size(shaderPath);
        std::vector<uint8_t> buffer(size);
        file.read(reinterpret_cast<char*>(buffer.data()), size);
        
        return buffer;
    }
}
