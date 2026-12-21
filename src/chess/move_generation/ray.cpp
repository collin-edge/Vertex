#include "ray.h"

constexpr Bitboard reverseBits(Bitboard x)
{
    x = ((x >> 1) & 0x5555555555555555ULL) | ((x & 0x5555555555555555ULL) << 1);
    x = ((x >> 2) & 0x3333333333333333ULL) | ((x & 0x3333333333333333ULL) << 2);
    x = ((x >> 4) & 0x0F0F0F0F0F0F0F0FULL) | ((x & 0x0F0F0F0F0F0F0F0FULL) << 4);
    x = ((x >> 8) & 0x00FF00FF00FF00FFULL) | ((x & 0x00FF00FF00FF00FFULL) << 8);
    x = ((x >> 16) & 0x0000FFFF0000FFFFULL) | ((x & 0x0000FFFF0000FFFFULL) << 16);

    return (x >> 32) | (x << 32);
}

Bitboard hq(Bitboard occupied, Bitboard sq, Bitboard mask)
{
    occupied &= mask;

    Bitboard forward = occupied - (sq << 1);
    Bitboard reverse = reverseBits(reverseBits(occupied) - (reverseBits(sq) << 1));

    return (forward ^ reverse) & mask;
}

Bitboard Ray::rankAttacks(Square sq, Bitboard occupied)
{
    return hq(occupied, square_bb(sq), rank_bb(sq));
}

Bitboard Ray::fileAttacks(Square sq, Bitboard occupied)
{
    return hq(occupied, square_bb(sq), file_bb(sq));
}

Bitboard Ray::diagonalAttacks(Square sq, Bitboard occupied)
{
    return hq(occupied, square_bb(sq), DIAGONAL[sq]);
}

Bitboard Ray::antiDiagonalAttacks(Square sq, Bitboard occupied)
{
    return hq(occupied, square_bb(sq), ANTIDIAGONAL[sq]);
}

// full scalar rays

Bitboard Ray::rookAttacks(Square sq, Bitboard occupied)
{
    return rankAttacks(sq, occupied) | fileAttacks(sq, occupied);
}

Bitboard Ray::bishopAttacks(Square sq, Bitboard occupied)
{
    return diagonalAttacks(sq, occupied) | antiDiagonalAttacks(sq, occupied);
}