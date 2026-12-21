#pragma once

#include "../bitboards.h"

// using Hyperbola Quintessence, we generate a complete ray all at once instead of needing attack tables

namespace Ray
{
    Bitboard rankAttacks(Square sq, Bitboard occupied);
    Bitboard fileAttacks(Square sq, Bitboard occupied);
    Bitboard diagonalAttacks(Square sq, Bitboard occupied);
    Bitboard antiDiagonalAttacks(Square sq, Bitboard occupied);

    // full scalar rays

    Bitboard rookAttacks(Square sq, Bitboard occupied);
    Bitboard bishopAttacks(Square sq, Bitboard occupied);
}