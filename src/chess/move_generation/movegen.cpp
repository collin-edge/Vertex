#include "movegen.h"

void checkEnPassant(MoveList& moves, const Position& position, AttackInfo enemyPieces)
{
    Square ep = position.getEnPassant();

    if (ep == NO_SQUARE)
        return;

    PColor sideToMove = position.getSideToMove();
    Bitboard pawns = position.getBB(makePiece(sideToMove, PType::PAWN));
    Bitboard candidates;

    if (sideToMove == PColor::WHITE)
        candidates = ((square_bb(ep) >> 7) & ~FILE_A) | ((square_bb(ep) >> 9) & ~FILE_H);
    else
        candidates = ((square_bb(ep) << 9) & ~FILE_A) | ((square_bb(ep) << 7) & ~FILE_H);

    candidates &= pawns;

    if (!candidates)
        return;

    Square kingSquare = position.getKingSquare(sideToMove);
    Square capturedSquare = static_cast<Square>(ep + (sideToMove == PColor::WHITE ? -8 : 8));
    Bitboard friendly = position.getOccupied(sideToMove);

    enemyPieces.pawns &= ~square_bb(capturedSquare);

    while (candidates)
    {
        Square from = popLSB(candidates);

        Bitboard hypotheticalFriendly = (friendly & ~square_bb(from)) | square_bb(ep);

        if (!Attacks::getAttackers(kingSquare, sideToMove, hypotheticalFriendly, enemyPieces))
        {
            moves.append(MovePacker::encodeMove(from, ep, MovePacker::Flag::EN_PASSANT));
        }
    }
}

void generatePawnMoves(MoveList& moves, const Position& position, const MoveConstraints& constraints)
{
    PColor sideToMove = position.getSideToMove();
    Bitboard enemy = position.getOccupied(sideToMove == PColor::WHITE ? PColor::BLACK : PColor::WHITE);
    Bitboard occupied = position.getOccupied();
    Bitboard empty = ~occupied;

    Bitboard pawns = position.getBB(makePiece(sideToMove, PType::PAWN));
    Bitboard pinnedPawns = pawns & constraints.pinnedPieces;
    Bitboard startingPawns = pawns & (sideToMove == PColor::WHITE ? RANK_2 : RANK_7);

    pawns &= ~pinnedPawns;

    const int dir = sideToMove == PColor::WHITE ? 8 : -8;
    const Bitboard promotionRank = sideToMove == PColor::WHITE ? RANK_8 : RANK_1;

    const MovePacker::Flag promotionFlags[4] = {
        MovePacker::Flag::QUEEN,
        MovePacker::Flag::ROOK,
        MovePacker::Flag::BISHOP,
        MovePacker::Flag::KNIGHT
    };

    auto appendPawnMove = [&](Square from, Square to, MovePacker::Flag flag)
    {
        if (square_bb(to) & promotionRank)
        {
            for (auto promotion : promotionFlags)
                moves.append(MovePacker::encodeMove(from, to, promotion));
        }
        else
        {
            moves.append(MovePacker::encodeMove(from, to, flag));
        }
    };

    Bitboard singlePushes = 0;
    Bitboard doublePushes = 0;

    Bitboard leftCaptures = 0;
    Bitboard rightCaptures = 0;

    // single pushes
    if (sideToMove == PColor::WHITE)
        singlePushes = pawns << 8;
    else
        singlePushes = pawns >> 8;

    singlePushes &= empty;

    // double pushes
    if (sideToMove == PColor::WHITE)
    {
        doublePushes = ((pawns & startingPawns) << 8) & empty;
        doublePushes = (doublePushes << 8) & empty;
    }
    else
    {
        doublePushes = ((pawns & startingPawns) >> 8) & empty;
        doublePushes = (doublePushes >> 8) & empty;
    }

    // captures
    if (sideToMove == PColor::WHITE)
    {
        leftCaptures = (pawns & ~FILE_A) << 7;
        rightCaptures = (pawns & ~FILE_H) << 9;
    }
    else
    {
        leftCaptures  = (pawns & ~FILE_A) >> 9;
        rightCaptures = (pawns & ~FILE_H) >> 7;
    }

    leftCaptures &= enemy;
    rightCaptures &= enemy;

    singlePushes &= constraints.evasionMask;
    doublePushes &= constraints.evasionMask;
    leftCaptures &= constraints.evasionMask;
    rightCaptures &= constraints.evasionMask;

    while (pinnedPawns)
    {
        Square from = popLSB(pinnedPawns);
        Bitboard pinMask = constraints.pinMasks[from];

        Square singleTo = static_cast<Square>(from + dir);

        if ((square_bb(singleTo) & empty & pinMask & constraints.evasionMask) != 0)
        {
            appendPawnMove(from, singleTo, MovePacker::Flag::NONE);

            if (square_bb(from) & startingPawns)
            {
                Square doubleTo = static_cast<Square>(from + dir * 2);

                if ((square_bb(doubleTo) & empty & pinMask & constraints.evasionMask) != 0)
                {
                    moves.append(MovePacker::encodeMove(from, doubleTo, MovePacker::Flag::DOUBLE_PAWN_PUSH));
                }
            }
        }

        Bitboard attacks = Attacks::getPawnAttacks(from, sideToMove) & enemy & pinMask & constraints.evasionMask;

        while (attacks)
        {
            Square to = popLSB(attacks);
            appendPawnMove(from, to, MovePacker::Flag::NONE);
        }
    }

    while (singlePushes)
    {
        Square to = popLSB(singlePushes);
        Square from = static_cast<Square>(to - dir);

        appendPawnMove(from, to, MovePacker::Flag::NONE);
    }

    while (doublePushes)
    {
        Square to = popLSB(doublePushes);
        Square from = static_cast<Square>(to - dir * 2);

        moves.append(MovePacker::encodeMove(from, to, MovePacker::Flag::DOUBLE_PAWN_PUSH));
    }

    while (leftCaptures)
    {
        Square to = popLSB(leftCaptures);
        Square from = static_cast<Square>(sideToMove == PColor::WHITE ? to - 7 : to + 9);

        appendPawnMove(from, to, MovePacker::Flag::NONE);
    }

    while (rightCaptures)
    {
        Square to = popLSB(rightCaptures);
        Square from = static_cast<Square>(sideToMove == PColor::WHITE ? to - 9 : to + 7);

        appendPawnMove(from, to, MovePacker::Flag::NONE);
    }
}

// for now, this is going to assume we need to generate every single sliding move
// this can be changed later to only need to generate specific sliding pieces
void generateSlidingMoves(MoveList& moves, const Position& position, const MoveConstraints& constraints)
{
    PColor sideToMove = position.getSideToMove();

    Bitboard friendly = position.getOccupied(sideToMove);
    Bitboard occupied = position.getOccupied();

    Bitboard bishops = position.getBB(makePiece(sideToMove, PType::BISHOP));
    Bitboard rooks = position.getBB(makePiece(sideToMove, PType::ROOK));
    Bitboard queens = position.getBB(makePiece(sideToMove, PType::QUEEN));

    // generate scalar moves

    auto generate = [&](Bitboard pieces, bool diagonal, bool orthogonal)
    {
        while (pieces)
        {
            Square from = popLSB(pieces);

            Bitboard attacks = 0;

            if (diagonal)
                attacks |= Ray::bishopAttacks(from, occupied);

            if (orthogonal)
                attacks |= Ray::rookAttacks(from, occupied);

            attacks &= ~friendly;
            attacks &= constraints.evasionMask;
            attacks &= constraints.pinMasks[from];

            while (attacks)
            {
                Square to = popLSB(attacks);
                moves.append(MovePacker::encodeMove(from, to));
            }
        }
    };

    generate(bishops, true, false);
    generate(rooks, false, true);
    generate(queens, true, true);
}

bool canCastle(Square kingStart, Square kingDestination, Square rookSquare, Square rookDestination, Bitboard friendlyOccupied, const AttackInfo& enemyPieces, Bitboard fullOccupied, PColor sideToMove)
{
    Bitboard emptyReq = BETWEEN[kingStart][kingDestination] | square_bb(kingDestination) | BETWEEN[rookSquare][rookDestination] | square_bb(rookDestination);
    emptyReq &= ~(square_bb(kingStart) | square_bb(rookSquare));

    if (emptyReq & fullOccupied)
        return false;

    // remove the rook and king from occupancy
    friendlyOccupied &= ~(square_bb(kingStart) | square_bb(rookSquare));

    Bitboard kingPath = BETWEEN[kingStart][kingDestination] | square_bb(kingDestination);
    while (kingPath)
    {
        Square candidate = popLSB(kingPath);
        if (Attacks::getAttackers(candidate, sideToMove, friendlyOccupied, enemyPieces))
        {
            return false;
        }
    }

    return true;
}

void generateCastling(MoveList& moves, const Position& position, const AttackInfo& enemyPieces)
{
    PColor sideToMove = position.getSideToMove();
    Square kingSquare = position.getKingSquare(sideToMove);

    Bitboard friendlyOccupied = position.getOccupied(sideToMove);
    Bitboard fullOccupied = position.getOccupied();

    bool isWhite = sideToMove == PColor::WHITE;

    int rightOffset = isWhite ? 0 : 2;
    int homeRank = isWhite ? 0 : 7;

    for (int i = 0; i < 2; ++i)
    {
        int right = rightOffset + i;

        if (!position.canCastle(right))
            continue;

        bool isKingside = i == 0;

        Square kingDestination = homeRank * 8 + (isKingside ? 6 : 2);
        Square rookDestination = homeRank * 8 + (isKingside ? 5 : 3);

        Square rookSquare = position.getCastlingRookSquare(right);

        if (canCastle(kingSquare, kingDestination, rookSquare, rookDestination, friendlyOccupied, enemyPieces, fullOccupied, sideToMove))
        {
            auto flag = isKingside ? MovePacker::Flag::CASTLE_KINGSIDE : MovePacker::Flag::CASTLE_QUEENSIDE;
            moves.append(MovePacker::encodeMove(kingSquare, kingDestination, flag));
        }
    }
}

// generates EVERY legal move
void MoveGenerator::generateLegalMoves(MoveList& moves, const Position& position, const Hints& hints)
{
    PColor sideToMove = position.getSideToMove();
    PColor enemyColor = (sideToMove == PColor::WHITE ? PColor::BLACK : PColor::WHITE);

    Bitboard friendly = position.getOccupied(sideToMove);

    AttackInfo enemyPieces = {
        position.getBB(makePiece(enemyColor, PType::KING)),
        position.getBB(makePiece(enemyColor, PType::PAWN)),
        position.getBB(makePiece(enemyColor, PType::KNIGHT)),
        position.getBB(makePiece(enemyColor, PType::BISHOP)),
        position.getBB(makePiece(enemyColor, PType::ROOK)),
        position.getBB(makePiece(enemyColor, PType::QUEEN)),
    };

    MoveConstraints constraints = generateConstraints(position, enemyPieces);

    int checkers = popcount(constraints.checkers);

    // king moves are really annoying

    Square kingSquare = position.getKingSquare(sideToMove);
    Bitboard candidates = Attacks::getKingAttacks(kingSquare);
    candidates &= ~friendly;

    while (candidates)
    {
        Square to = popLSB(candidates);
        Bitboard targetBB = square_bb(to);

        Bitboard hypotheticalFriendly = (friendly & ~square_bb(kingSquare)) | targetBB;

        Piece captured = position.getPiece(to);
        Bitboard* capturedBB = nullptr;

        if (captured != EMPTY)
        {
            switch (getType(captured))
            {
                case PType::PAWN: capturedBB = &enemyPieces.pawns; break;
                case PType::KNIGHT: capturedBB = &enemyPieces.knights; break;
                case PType::BISHOP: capturedBB = &enemyPieces.bishops; break;
                case PType::ROOK: capturedBB = &enemyPieces.rooks; break;
                case PType::QUEEN: capturedBB = &enemyPieces.queens; break;
                case PType::KING: capturedBB = &enemyPieces.king; break; // uh this can never happen but JUST INCASE this somehow appears
                default: break;
            }
        }

        if (capturedBB)
            *capturedBB ^= targetBB;
        
        if (!Attacks::getAttackers(to, sideToMove, hypotheticalFriendly, enemyPieces))
        {
            moves.append(MovePacker::encodeMove(kingSquare, to));
        }

        if (capturedBB)
            *capturedBB ^= targetBB;
    }

    if (checkers >= 2)
        return; // a double check can only be resolved with a king move

    if (checkers == 0) generateCastling(moves, position, enemyPieces);

    generatePawnMoves(moves, position, constraints);
    checkEnPassant(moves, position, enemyPieces);

    // with knights, it's honestly simpler to just popLSB over it, rather than trying to bulk generate and then attempt to reconstruct the source square
    Bitboard knights = position.getBB(makePiece(sideToMove, PType::KNIGHT));
    knights &= ~constraints.pinnedPieces;

    while (knights)
    {
        Square from = popLSB(knights);

        Bitboard destinations = Attacks::getKnightAttacks(from);

        destinations &= ~friendly;
        destinations &= constraints.evasionMask;

        while (destinations)
        {
            Square to = popLSB(destinations);
            moves.append(MovePacker::encodeMove(from, to));
        }
    }

    generateSlidingMoves(moves, position, constraints);
}