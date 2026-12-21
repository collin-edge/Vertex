#pragma once

#include "../position.h"
#include "ray.h"

struct AttackInfo
{
    Bitboard king;
    Bitboard pawns;
    Bitboard knights;
    Bitboard bishops;
    Bitboard rooks;
    Bitboard queens;
};

namespace Attacks
{
    // these three functions' only jobs is to construct every hypothetical square where a piece attacks.
    Bitboard getPawnAttacks(Bitboard pawns, PColor color);
    Bitboard getPawnAttacks(Square sq, PColor color);

    Bitboard getKnightAttacks(Bitboard knights);
    Bitboard getKnightAttacks(Square sq);

    Bitboard getKingAttacks(Square sq);

    Bitboard getAttackers(Square sq, PColor color, Bitboard friendlyOccupied, const AttackInfo& enemy);
}

extern Bitboard KING_ATTACKS[64];

void generateKingAttacks();