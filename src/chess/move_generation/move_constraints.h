#pragma once

#include "../position.h"
#include "ray.h"
#include "attacks.h"

struct MoveConstraints
{
    Bitboard checkers;
    Bitboard evasionMask;

    Bitboard pinMasks[64];
    Bitboard pinnedPieces = 0;
};

void generatePinMasks(MoveConstraints& constraints, const Position& position);

MoveConstraints generateConstraints(const Position& position, const AttackInfo& enemy);