#pragma once

#include "move_constraints.h"
#include "attacks.h"

// Eventually, what i plan on doing is having Move Generation be guided off of what the Search thinks it wants to prioritize higher
struct Hints {};

namespace MoveGenerator
{
    void generateLegalMoves(MoveList& moves, const Position& position, const Hints& hints);
}