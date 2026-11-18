#pragma once

#include <stdint.h>
#include <vector>

namespace Mock {

inline unsigned showCalls = 0;
inline bool showSuccess = true;
inline std::vector<uint8_t> pixels;

inline void reset()
{
    showCalls = 0;
    showSuccess = true;
    pixels.clear();
}

} // namespace Mock
