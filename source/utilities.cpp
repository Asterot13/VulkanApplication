#include "utilities.h"
#include "precomp.h"
#include <gsl/zstring>

namespace veng
{
    bool streq(gsl::czstring s1, gsl::czstring s2)
    {
        return std::strcmp(s1, s2) == 0;
    }
}
