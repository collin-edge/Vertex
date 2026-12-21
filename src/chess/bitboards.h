#pragma once

#include <cstdlib>
#include "types.h"

// can just shift the A file bitboard by 1 to get the next file
constexpr Bitboard FILE_A = 0x0101010101010101;
constexpr Bitboard FILE_B = FILE_A << 1;
constexpr Bitboard FILE_C = FILE_A << 2;
constexpr Bitboard FILE_D = FILE_A << 3;
constexpr Bitboard FILE_E = FILE_A << 4;
constexpr Bitboard FILE_F = FILE_A << 5;
constexpr Bitboard FILE_G = FILE_A << 6;
constexpr Bitboard FILE_H = FILE_A << 7;

// same thing with ranks, but they're all separated by 8, so shift by 8 for the next rank
constexpr Bitboard RANK_1 = 0xFFULL;
constexpr Bitboard RANK_2 = RANK_1 << 8;
constexpr Bitboard RANK_3 = RANK_1 << 16;
constexpr Bitboard RANK_4 = RANK_1 << 24;
constexpr Bitboard RANK_5 = RANK_1 << 32;
constexpr Bitboard RANK_6 = RANK_1 << 40;
constexpr Bitboard RANK_7 = RANK_1 << 48;
constexpr Bitboard RANK_8 = RANK_1 << 56;

constexpr Bitboard DARK_SQUARES = 0xAA55AA55AA55AA55ULL;
constexpr Bitboard LIGHT_SQUARES = ~DARK_SQUARES;

constexpr Bitboard file_bb(int file)
{ 
    return FILE_A << file;
}

constexpr Bitboard file_bb(Square sq)
{
    return file_bb(sq & 7);
}

constexpr Bitboard rank_bb(int rank)
{ 
    return RANK_1 << (rank * 8);
}

constexpr Bitboard rank_bb(Square sq)
{ 
    return rank_bb(sq >> 3); 
}

// useful bitboard operations

constexpr Bitboard square_bb(Square sq) 
{
    return 1ULL << sq;
}

inline int popcount(Bitboard bb)
{
    return __builtin_popcountll(bb);
}

inline Square lsb(Bitboard bb)
{
    return static_cast<Square>(__builtin_ctzll(bb));
}

inline Square msb(Bitboard bb)
{
    return static_cast<Square>(63 - __builtin_clzll(bb));
}

inline Square popLSB(Bitboard& bb)
{
    Square sq = lsb(bb);
    bb &= bb - 1;
    return sq;
}

extern Bitboard BETWEEN[64][64];

void buildBetweenTables();

extern Bitboard DIAGONAL[64];
extern Bitboard ANTIDIAGONAL[64];

void buildDiagonals();