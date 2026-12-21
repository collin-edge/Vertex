#pragma once

#include "position.h"
#include "move_generation/movegen.h"

#include <string>
#include <iostream>
#include <cstdint>

uint64_t perft(Position& position, int depth)
{
    if (depth == 0)
        return 1;

    MoveList moves;
    Hints hints{};

    MoveGenerator::generateLegalMoves(moves, position, hints);

    uint64_t nodes = 0;

    for (Move m : moves)
    {
        UndoInfo undo = position.makeMove(m);

        nodes += perft(position, depth - 1);

        position.undoMove(undo);
    }

    return nodes;
}