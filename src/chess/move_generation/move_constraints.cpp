#include "move_constraints.h"
#include "../../simd.h"

void generatePinMasks(MoveConstraints& constraints, const Position& position)
{
    for (auto& mask : constraints.pinMasks)
        mask = ~Bitboard{0};

    constraints.pinnedPieces = 0;

    PColor color = position.getSideToMove();
    PColor enemyColor = color == PColor::WHITE ? PColor::BLACK : PColor::WHITE;
    Bitboard friendly = position.getOccupied(color);
    Bitboard enemy = position.getOccupied(enemyColor);
    Square kingSquare = position.getKingSquare(color);

    Bitboard rookAttacks = Ray::rookAttacks(kingSquare, enemy);
    Bitboard bishopAttacks = Ray::bishopAttacks(kingSquare, enemy);

    Bitboard enemyRooks = position.getBB(makePiece(enemyColor, PType::ROOK));
    Bitboard enemyQueens = position.getBB(makePiece(enemyColor, PType::QUEEN));
    Bitboard enemyBishops = position.getBB(makePiece(enemyColor, PType::BISHOP));

    Bitboard orthogonalSliders = enemyRooks | enemyQueens;
    Bitboard diagonalSliders = enemyBishops | enemyQueens;

    Bitboard pinners = (rookAttacks & orthogonalSliders) | (bishopAttacks & diagonalSliders);

    while (pinners)
    {
        Square pinner = popLSB(pinners);

        Bitboard between = BETWEEN[kingSquare][pinner];

        Bitboard blockers = between & friendly;

        if (blockers && !(blockers & (blockers - 1))) // i like doing this more than a full population count
        {
            Square pinnedSquare = lsb(blockers);

            constraints.pinMasks[pinnedSquare] = between | square_bb(pinner) | square_bb(kingSquare);
            constraints.pinnedPieces |= square_bb(pinnedSquare);
        }
    }
}

MoveConstraints generateConstraints(const Position& position, const AttackInfo& enemyPieces)
{
    PColor sideToMove = position.getSideToMove();
    Square kingSquare = position.getKingSquare(sideToMove);

    MoveConstraints constraints;
    constraints.evasionMask = ~Bitboard{0};

    constraints.checkers = Attacks::getAttackers(kingSquare, sideToMove, position.getOccupied(sideToMove), enemyPieces);
    int checkersAmount = popcount(constraints.checkers);

    if (checkersAmount >= 2) constraints.evasionMask = 0;
    else if (checkersAmount == 1)
    {
        Square checkerSquare = lsb(constraints.checkers);

        constraints.evasionMask = 1ULL << checkerSquare;

        // now check if it's a slider

        Bitboard checkerBB = square_bb(checkerSquare);

        bool isSlider = checkerBB & (enemyPieces.bishops | enemyPieces.rooks | enemyPieces.queens);
        if (isSlider)
        {
            constraints.evasionMask |= BETWEEN[kingSquare][checkerSquare];
        }
    }

    generatePinMasks(constraints, position);

    return constraints;
}