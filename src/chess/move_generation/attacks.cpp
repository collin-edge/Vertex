#include "attacks.h"

#include "../../simd.h"

Bitboard Attacks::getAttackers(Square sq, PColor color, Bitboard friendlyOccupied, const AttackInfo& enemy)
{
    Bitboard occupied = friendlyOccupied | (enemy.king | enemy.pawns | enemy.knights | enemy.bishops | enemy.rooks | enemy.queens);
    Bitboard attackers = 0;

    attackers |= getPawnAttacks(sq, color) & enemy.pawns;
    attackers |= getKnightAttacks(sq) & enemy.knights;
    attackers |= getKingAttacks(sq) & enemy.king;

    attackers |= Ray::rookAttacks(sq, occupied) & (enemy.rooks | enemy.queens);
    attackers |= Ray::bishopAttacks(sq, occupied) & (enemy.bishops | enemy.queens);    

    return attackers;
}

constexpr Bitboard NOT_FILE_A = ~FILE_A;
constexpr Bitboard NOT_FILE_H = ~FILE_H;

Bitboard Attacks::getPawnAttacks(Bitboard pawns, PColor color)
{
    if (color == PColor::WHITE)
        return ((pawns & NOT_FILE_A) << 7) | ((pawns & NOT_FILE_H) << 9);
    else
        return ((pawns & NOT_FILE_A) >> 9) | ((pawns & NOT_FILE_H) >> 7);
}

Bitboard Attacks::getPawnAttacks(Square sq, PColor color)
{
    return getPawnAttacks(square_bb(sq), color);
}

constexpr Bitboard NOT_FILE_AB = ~(FILE_A | FILE_B);
constexpr Bitboard NOT_FILE_GH = ~(FILE_G | FILE_H);

Bitboard Attacks::getKnightAttacks(Bitboard knights)
{
    return ((knights & NOT_FILE_A) << 15) |
        ((knights & NOT_FILE_H) << 17) |
        ((knights & NOT_FILE_AB) << 6) |
        ((knights & NOT_FILE_GH) << 10) |
        ((knights & NOT_FILE_H) >> 15) |
        ((knights & NOT_FILE_A) >> 17) |
        ((knights & NOT_FILE_GH) >> 6) |
        ((knights & NOT_FILE_AB) >> 10);
}

Bitboard Attacks::getKnightAttacks(Square sq)
{
    return getKnightAttacks(square_bb(sq));
}

Bitboard Attacks::getKingAttacks(Square sq)
{
    return KING_ATTACKS[sq];
}

Bitboard KING_ATTACKS[64];

void generateKingAttacks()
{
    constexpr int directions[8] = {
        8, -8,
        1, -1,
        9, 7,
        -7, -9
    };

    for (int i = 0; i < 64; ++i)
    {
        int file = i % 8;
        int rank = i / 8;

        Bitboard attacks = 0;

        for (int dir : directions)
        {
            int target = i + dir;

            if (target < 0 || target >= 64)
                continue;

            int targetRank = target / 8;
            int targetFile = target & 7;

            if (abs(targetRank - rank) > 1 || abs(targetFile - file) > 1)
                continue;

            attacks |= square_bb(static_cast<Square>(target));
        }

        KING_ATTACKS[i] = attacks;
    }
}