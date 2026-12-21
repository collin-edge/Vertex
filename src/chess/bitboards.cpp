#include "bitboards.h"

Bitboard BETWEEN[64][64];

void buildBetweenTables()
{
    for (int a = 0; a < 64; ++a)
    {
        for (int b = 0; b < 64; ++b)
        {
            if (a == b) continue;

            // we can narrow down the direction between A and B
            int aFile = a % 8;
            int aRank = a / 8;

            int bFile = b % 8;
            int bRank = b / 8;

            int fileDiff = bFile - aFile;
            int rankDiff = bRank - aRank;

            int fileStep = 0;
            int rankStep = 0;

            if (fileDiff == 0)
            {
                // same file, so vertical line
                rankStep = (rankDiff > 0) ? 1 : -1;
            }
            else if (rankDiff == 0)
            {
                // same rank, so horizontal line
                fileStep = (fileDiff > 0) ? 1 : -1;
            }
            else if (abs(fileDiff) == abs(rankDiff))
            {
                // diagonal
                fileStep = (fileDiff > 0) ? 1 : -1;
                rankStep = (rankDiff > 0) ? 1 : -1;
            }
            else
            {
                // not aligned
                continue;
            }

            int file = aFile + fileStep;
            int rank = aRank + rankStep;

            while (file != bFile || rank != bRank)
            {
                int idx = rank * 8 + file;
                BETWEEN[a][b] |= 1ULL << idx;

                file += fileStep;
                rank += rankStep;
            }
        }
    }
}

Bitboard DIAGONAL[64];
Bitboard ANTIDIAGONAL[64];

void buildDiagonals()
{
    for (int sq = 0; sq < 64; ++sq)
    {
        int rank = sq >> 3;
        int file = sq & 7;

        Bitboard diagonal = 0;
        Bitboard antiDiagonal = 0;

        for (int r = 0; r < 8; ++r)
        {
            for (int f = 0; f < 8; ++f)
            {
                if (r - f == rank - file)
                    diagonal |= square_bb(r * 8 + f);
                if (r + f == rank + file)
                    antiDiagonal |= square_bb(r * 8 + f);
            }
        }

        DIAGONAL[sq] = diagonal;
        ANTIDIAGONAL[sq] = antiDiagonal;
    }
}