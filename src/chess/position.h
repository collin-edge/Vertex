#pragma once

#include <string_view>
#include <iostream>
#include "bitboards.h"
#include "zobrist.h"
#include "moves.h"
#include "../uci/status.h"

struct UndoInfo
{
    Move move;
    Piece capturedPiece = EMPTY;

    std::array<Square, 4> castlingRights{
        NO_SQUARE,
        NO_SQUARE,
        NO_SQUARE,
        NO_SQUARE
    };

    uint8_t enPassantSquare;

    uint16_t halfmoveClock;

    uint64_t key = 0;
};

// the very core of the engine, where the actual chess lies
struct Position
{
private:
    Bitboard pieceBB[14]; // there's two bitboards that go unused here, but it makes it really easy to go pieceBB[makePiece(..)]
    Piece mailbox[64]; // this is only used for the O(1) lookup for when we need to find a piece on a square.
    Bitboard occupied[2]; // for black and white - total occupancy can be derived with WHITE | BLACK

    Square kingSquare[2];

    PColor sideToMove;

    std::array<Square, 4> castlingRights{
        NO_SQUARE,
        NO_SQUARE,
        NO_SQUARE,
        NO_SQUARE
    };

    Square enPassantSquare = NO_SQUARE; // The target square that a pawn would move to whenever capturing with En Passant, that's what FEN does

    uint16_t halfmoveClock;

    uint64_t key = 0;

public:
    void add(Piece piece, Square sq);
    void remove(Square sq);
    void move(Square start, Square end);

    void switchTurn();
    void clearCastlingRight(std::size_t right);
    void setEnPassant(Square square);
    void clearEnPassant();

    UndoInfo makeMove(Move move);
    void undoMove(const UndoInfo& undo);

    Status constructPosition(std::string_view fen);

    // literally a million getter functions

    constexpr Bitboard getBB(Piece piece) const
    {
        return pieceBB[piece];
    }

    constexpr Piece getPiece(Square sq) const
    {
        return mailbox[sq];
    }

    constexpr Bitboard getOccupied(PColor color) const
    {
        return occupied[(static_cast<int>(color) / 8)];
    }

    constexpr Bitboard getOccupied() const
    {
        return occupied[0] | occupied[1];
    }

    constexpr Square getKingSquare(PColor color) const
    {
        return kingSquare[static_cast<int>(color) / 8];
    }

    constexpr PColor getSideToMove() const
    {
        return sideToMove;
    }

    constexpr bool canCastle(std::size_t right) const
    {
        return castlingRights[right] != NO_SQUARE;
    }

    constexpr Square getCastlingRookSquare(std::size_t right) const
    {
        return castlingRights[right];
    }

    constexpr Square getEnPassant() const
    {
        return enPassantSquare;
    }

    constexpr uint16_t getHalfmoveClock() const
    {
        return halfmoveClock;
    }
};