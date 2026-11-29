#pragma once

// even though I'm switching to g++, I'll do this. Makes my life easier!

#include <cstdint>

#ifdef _MSC_VER
    #include <intrin.h>

    inline unsigned char bitscanForward64(unsigned long* index, uint64_t value)
    {
        return _BitScanForward64(index, value);
    }

    inline unsigned char bitscanReverse64(unsigned long* index, uint64_t value)
    {
        return _BitScanReverse64(index, value);
    }

    inline int popcount64(uint64_t value)
    {
        return static_cast<int>(__popcnt64(value));
    }
#else

    inline unsigned char bitscanForward64(unsigned long* index, uint64_t value)
    {
        if (value == 0)
            return 0;

        *index = static_cast<unsigned long>(__builtin_ctzll(value));
        return 1;
    }

    inline unsigned char bitscanReverse64(unsigned long* index, uint64_t value)
    {
        if (value == 0)
            return 0;

        *index = static_cast<unsigned long>(63 - __builtin_clzll(value));

        return 1;
    }

    inline int popcount64(uint64_t value)
    {
        return __builtin_popcountll(value);
    }

#endif