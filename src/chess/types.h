#pragma once

#include <cstdint>

using Bitboard = uint64_t;

using Square = uint8_t;
constexpr Square NO_SQUARE = 0x40; // since squares are indexed 0-63, 64 can be a "No Square". I dunno if i'll need this, can delete later

using Move = uint16_t;
constexpr Move NO_MOVE = UINT16_MAX; // technically, i could also use just 0 for this, but that can get easier to confuse when debugging

using ScoredMove = uint32_t; // 16 bits for the move, 16 bits for it's hint score

/*
* You can OR together a PColor and a PType to get a full piece
* Let's take a White Pawn for example. you OR together 00000000 (just 0), and 00000001
* Black Pawn, you OR together 00001000 and 00000001. you get 00001001

* You can get a piece's color by ANDing it with 8, piece & 0x08
* You can get a piece's type by ANDing it with 7, piece & 0x07
*/

using Piece = uint8_t;

enum class PColor : uint8_t 
{
    WHITE = 0,
    BLACK = 8
};

enum class PType : uint8_t 
{
    KING = 0,
    PAWN = 1,
    KNIGHT = 2,
    BISHOP = 3,
    ROOK = 4,
    QUEEN = 5,
};

constexpr Piece makePiece(PColor color, PType type) 
{
    return static_cast<Piece>(color) | static_cast<Piece>(type);
}

constexpr PColor getColor(Piece piece) 
{
    return static_cast<PColor>(piece & 0x08);
}

constexpr PType getType(Piece piece) 
{
    return static_cast<PType>(piece & 0x07);
}

// 13 is the highest value a piece value can have, so 14 can be safely considered an empty piece
// The highest value piece would be a Black Queen, OR together 00001000 and 00000101, you get 00001101, which is 13
constexpr Piece EMPTY = 0x0E;

// castling rights
constexpr uint8_t WHITE_KINGSIDE = 1 << 0;
constexpr uint8_t WHITE_QUEENSIDE = 1 << 2;
constexpr uint8_t BLACK_KINGSIDE = 1 << 3;
constexpr uint8_t BLACK_QUEENSIDE = 1 << 4;