#include "position.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cassert>

namespace
{
    constexpr int WHITE_KINGSIDE = 0;
    constexpr int WHITE_QUEENSIDE = 1;
    constexpr int BLACK_KINGSIDE = 2;
    constexpr int BLACK_QUEENSIDE = 3;

    constexpr int getColorOffset(PColor color)
    {
        return color == PColor::WHITE ? 0 : 2;
    }

    constexpr int getHomeRank(PColor color)
    {
        return color == PColor::WHITE ? 0 : 7;
    }

    constexpr int getCastlingRightIndex(PColor color, bool kingside)
    {
        return getColorOffset(color) + (kingside ? 0 : 1);
    }
}

UndoInfo Position::makeMove(Move m)
{
    UndoInfo info;

    info.move = m;
    info.capturedPiece = EMPTY;
    info.castlingRights = castlingRights;
    info.enPassantSquare = enPassantSquare;
    info.halfmoveClock = halfmoveClock;
    info.key = key;

    Square start = MovePacker::getStart(m);
    Square end = MovePacker::getEnd(m);

    Piece piece = mailbox[start];

    auto flag = MovePacker::getFlag(m);

    PType type = getType(piece);

    clearEnPassant();

    if (flag == MovePacker::Flag::CASTLE_KINGSIDE || flag == MovePacker::Flag::CASTLE_QUEENSIDE)
    {
        bool kingside = flag == MovePacker::Flag::CASTLE_KINGSIDE;

        int rightIndex = getCastlingRightIndex(sideToMove, kingside);

        Square rookFrom = castlingRights[rightIndex];

        int homeRank = getHomeRank(sideToMove);
        Square rookTo = static_cast<Square>(homeRank * 8 + (kingside ? 5 : 3));

        Piece king = mailbox[start];
        Piece rook = mailbox[rookFrom];

        remove(start);
        remove(rookFrom);
        add(king, end);
        add(rook, rookTo);

        int firstRight = getColorOffset(sideToMove);

        clearCastlingRight(firstRight);
        clearCastlingRight(firstRight + 1);
    }
    else
    {
        if (mailbox[end] != EMPTY)
        {
            info.capturedPiece = mailbox[end];
            remove(end);
        }

        move(start, end);

        switch (flag)
        {
            case MovePacker::Flag::DOUBLE_PAWN_PUSH:
            {
                setEnPassant(end + (sideToMove == PColor::WHITE ? -8 : 8));
                break;
            }

            case MovePacker::Flag::EN_PASSANT:
            {
                Square capturedSquare = info.enPassantSquare + (sideToMove == PColor::WHITE ? -8 : 8);

                info.capturedPiece = mailbox[capturedSquare];
                remove(capturedSquare);
                break;
            }
            default: break;
        }

        if (MovePacker::isPromotion(flag))
        {
            remove(end);
            add(makePiece(sideToMove, MovePacker::promotedPiece(flag)), end);
        }

        if (type == PType::KING)
        {
            int firstRight = getColorOffset(sideToMove);

            clearCastlingRight(firstRight);
            clearCastlingRight(firstRight + 1);
        }

        for (int i = 0; i < 4; ++i)
        {
            if (castlingRights[i] != NO_SQUARE && castlingRights[i] == start)
            {
                clearCastlingRight(i);
            }
        }

        if (info.capturedPiece != EMPTY && getType(info.capturedPiece) == PType::ROOK)
        {
            for (int i = 0; i < 4; ++i)
            {
                if (castlingRights[i] != NO_SQUARE && castlingRights[i] == end)
                {
                    clearCastlingRight(i);
                }
            }
        }
    }

    if (type == PType::PAWN || info.capturedPiece != EMPTY)
        halfmoveClock = 0;
    else
        ++halfmoveClock;

    switchTurn();

    return info;
}

void Position::undoMove(const UndoInfo& undo)
{
    Square start = MovePacker::getStart(undo.move);
    Square end = MovePacker::getEnd(undo.move);

    MovePacker::Flag flag = MovePacker::getFlag(undo.move);

    switchTurn();

    if (flag == MovePacker::Flag::CASTLE_KINGSIDE || flag == MovePacker::Flag::CASTLE_QUEENSIDE)
    {
        bool kingside = flag == MovePacker::Flag::CASTLE_KINGSIDE;

        int rightIndex = getCastlingRightIndex(sideToMove, kingside);

        Square rookFrom = undo.castlingRights[rightIndex];

        int homeRank = getHomeRank(sideToMove);
        Square rookTo = static_cast<Square>(homeRank * 8 + (kingside ? 5 : 3));

        Piece king = mailbox[end];
        Piece rook = mailbox[rookTo];

        remove(end);
        remove(rookTo);
        add(king, start);
        add(rook, rookFrom);
    }
    else
    {
        if (flag == MovePacker::Flag::EN_PASSANT)
        {
            Square capturedSquare = end + (sideToMove == PColor::WHITE ? -8 : 8);
            add(undo.capturedPiece, capturedSquare);
        }

        if (MovePacker::isPromotion(flag))
        {
            remove(end);
            add(makePiece(sideToMove, PType::PAWN), start);
        }
        else
        {
            move(end, start);
        }

        if (undo.capturedPiece != EMPTY && flag != MovePacker::Flag::EN_PASSANT)
        {
            add(undo.capturedPiece, end);
        }
    }

    castlingRights = undo.castlingRights;
    enPassantSquare = undo.enPassantSquare;
    halfmoveClock = undo.halfmoveClock;

    key = undo.key;
}

void Position::add(Piece piece, Square sq)
{
    Bitboard bb = square_bb(sq);

    pieceBB[piece] |= bb;
    mailbox[sq] = piece;

    occupied[static_cast<int>(getColor(piece)) / 8] |= bb;

    key ^= Zobrist::PIECE_KEYS[piece][sq];

    if (getType(piece) == PType::KING)
    {
        kingSquare[static_cast<int>(getColor(piece)) / 8] = sq;
    }
}

void Position::remove(Square sq)
{
    Piece piece = mailbox[sq];

    Bitboard bb = square_bb(sq);

    pieceBB[piece] &= ~bb;
    mailbox[sq] = EMPTY;

    occupied[static_cast<int>(getColor(piece)) / 8] &= ~bb;

    key ^= Zobrist::PIECE_KEYS[piece][sq];
}

void Position::move(Square start, Square end)
{
    Piece piece = mailbox[start];

    Bitboard bb = square_bb(start) | square_bb(end);

    if (getType(piece) == PType::KING)
    {
        kingSquare[static_cast<int>(sideToMove) / 8] = end;
    }

    pieceBB[piece] ^= bb;

    occupied[static_cast<int>(getColor(piece)) / 8] ^= bb;

    mailbox[start] = EMPTY;
    mailbox[end] = piece;

    key ^= Zobrist::PIECE_KEYS[piece][start];
    key ^= Zobrist::PIECE_KEYS[piece][end];
}

void Position::switchTurn()
{
    key ^= Zobrist::SIDE_TO_MOVE;
    sideToMove = sideToMove == PColor::WHITE ? PColor::BLACK : PColor::WHITE;
}

void Position::clearCastlingRight(std::size_t right)
{
    Square rookSquare = castlingRights[right];

    if (rookSquare == NO_SQUARE)
        return;

    key ^= Zobrist::CASTLING_RIGHTS[right][rookSquare];

    castlingRights[right] = NO_SQUARE;
}

void Position::setEnPassant(Square square)
{
    if (enPassantSquare != NO_SQUARE) key ^= Zobrist::EN_PASSANT_FILE[enPassantSquare & 7];
    enPassantSquare = square;
    if (enPassantSquare != NO_SQUARE) key ^= Zobrist::EN_PASSANT_FILE[enPassantSquare & 7];
}

void Position::clearEnPassant()
{
    if (enPassantSquare != NO_SQUARE) key ^= Zobrist::EN_PASSANT_FILE[enPassantSquare & 7];
    enPassantSquare = NO_SQUARE;
}

std::string_view next_field(std::string_view& input)
{
    input.remove_prefix(std::min(input.find_first_not_of(' '), input.size()));

    size_t end = input.find(' ');

    auto field = input.substr(0, end);

    if (end == std::string_view::npos)
        input = {};
    else
        input.remove_prefix(end + 1);

    return field;
}

bool parseInt(std::string_view str, int& result)
{
    auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), result);

    return ec == std::errc{} && ptr == str.data() + str.size();
}

// i'm so sorry
Status Position::constructPosition(std::string_view fen)
{
    for (int i = 0; i < 14; ++i)
        pieceBB[i] = 0;

    for (int i = 0; i < 64; ++i)
        mailbox[i] = EMPTY;

    occupied[0] = 0;
    occupied[1] = 0;

    key = 0;

    castlingRights.fill(NO_SQUARE);

    enPassantSquare = NO_SQUARE;
    halfmoveClock = 0;

    sideToMove = PColor::WHITE;

    std::string_view pieces = next_field(fen);
    std::string_view side = next_field(fen);
    std::string_view castling = next_field(fen);
    std::string_view ep = next_field(fen);
    std::string_view halfmove = next_field(fen);
    std::string_view fullmove = next_field(fen);

    if (pieces.empty())
        return Status::error("Missing Fields! Required: Pieces");
    if (side.empty())
        return Status::error("Missing Fields! Required: Side To Move");
    if (castling.empty())
        return Status::error("Missing Fields! Required: Castling Rights");
    if (ep.empty())
        return Status::error("Missing Fields! Required: En Passant");
    if (halfmove.empty())
        return Status::error("Missing Fields! Required: Halfmove Clock");
    if (fullmove.empty())
        return Status::error("Missing Fields! Required: Fullmove Number");
    if (!fen.empty())
        return Status::error("Unexpected Trailing Fields!");

    int file = 0;
    int rank = 7;

    int whiteKings = 0;
    int blackKings = 0;

    for (char c : pieces)
    {
        if (c == '/')
        {
            if (file != 8)
                return Status::error("Invalid piece placement: Rank does not contain exactly 8 squares");

            file = 0;

            if (rank == 0)
                return Status::error("Invalid piece placement: Too many ranks");

            --rank;
        }
        else if (std::isdigit(static_cast<unsigned char>(c)))
        {
            int dig = c - '0';

            if (dig < 1 || dig > 8 || file + dig > 8)
                return Status::error("Invalid piece placement: Invalid empty-square count");

            file += dig;
        }
        else
        {
            Piece toadd;

            switch (c)
            {
                case 'K': toadd = makePiece(PColor::WHITE, PType::KING); break;
                case 'P': toadd = makePiece(PColor::WHITE, PType::PAWN); break;
                case 'N': toadd = makePiece(PColor::WHITE, PType::KNIGHT); break;
                case 'B': toadd = makePiece(PColor::WHITE, PType::BISHOP); break;
                case 'R': toadd = makePiece(PColor::WHITE, PType::ROOK); break;
                case 'Q': toadd = makePiece(PColor::WHITE, PType::QUEEN); break;
                case 'k': toadd = makePiece(PColor::BLACK, PType::KING); break;
                case 'p': toadd = makePiece(PColor::BLACK, PType::PAWN); break;
                case 'n': toadd = makePiece(PColor::BLACK, PType::KNIGHT); break;
                case 'b': toadd = makePiece(PColor::BLACK, PType::BISHOP); break;
                case 'r': toadd = makePiece(PColor::BLACK, PType::ROOK); break;
                case 'q': toadd = makePiece(PColor::BLACK, PType::QUEEN); break;
                default:
                    return Status::error("Invalid piece placement: Unrecognized piece character");
            }

            if (toadd == makePiece(PColor::WHITE, PType::KING))
                ++whiteKings;

            if (toadd == makePiece(PColor::BLACK, PType::KING))
                ++blackKings;

            if (file > 7)
                return Status::error("Invalid piece placement: Rank exceeds 8 squares");

            add(toadd, static_cast<Square>(rank * 8 + file));

            ++file;
        }
    }

    if (rank != 0 || file != 8)
        return Status::error("Invalid piece placement: Incomplete board description");

    if (whiteKings != 1)
        return Status::error("Invalid piece placement: Position must contain exactly one white king");
    if (blackKings != 1)
        return Status::error("Invalid piece placement: Position must contain exactly one black king");

    if (side == "w")
        sideToMove = PColor::WHITE;
    else if (side == "b")
        sideToMove = PColor::BLACK;
    else
        return Status::error("Invalid active color: Expected 'w' or 'b'");

    // there is ABSOLUTELY a better way to do this but i don't care LOL
    if (castling != "-")
    {
        for (char c : castling)
        {
            PColor color;
            int rookFile;
            int rightIndex;

            switch (c)
            {
                case 'K':
                    color = PColor::WHITE;
                    rookFile = 7;
                    rightIndex = WHITE_KINGSIDE;
                    break;
                case 'Q':
                    color = PColor::WHITE;
                    rookFile = 0;
                    rightIndex = WHITE_QUEENSIDE;
                    break;
                case 'k':
                    color = PColor::BLACK;
                    rookFile = 7;
                    rightIndex = BLACK_KINGSIDE;
                    break;
                case 'q':
                    color = PColor::BLACK;
                    rookFile = 0;
                    rightIndex = BLACK_QUEENSIDE;
                    break;
                default:
                {
                    if (c >= 'A' && c <= 'H')
                    {
                        color = PColor::WHITE;
                        rookFile = c - 'A';
                    }
                    else if (c >= 'a' && c <= 'h')
                    {
                        color = PColor::BLACK;
                        rookFile = c - 'a';
                    }
                    else
                    {
                        return Status::error("Invalid castling rights character");
                    }

                    Square king = getKingSquare(color);

                    int kingFile = king & 7;

                    if (rookFile == kingFile)
                        return Status::error("Invalid castling rights: Rook cannot share king's file");

                    rightIndex = getCastlingRightIndex(color, rookFile > kingFile);
                    break;
                }
            }

            Square king = getKingSquare(color);

            int homeRank = getHomeRank(color);

            if ((king / 8) != homeRank)
                return Status::error("Invalid castling rights: King is not on its home rank");

            Square rookSquare = static_cast<Square>(homeRank * 8 + rookFile);

            if (getPiece(rookSquare) != makePiece(color, PType::ROOK))
                return Status::error("Invalid castling rights: Expected rook is missing");

            bool kingside = rightIndex % 2 == 0;

            int kingFile = king & 7;

            if (kingside && rookFile <= kingFile)
                return Status::error("Invalid castling rights: Kingside rook must be right of king");
            if (!kingside && rookFile >= kingFile)
                return Status::error("Invalid castling rights: Queenside rook must be left of king");
            if (castlingRights[rightIndex] != NO_SQUARE)
                return Status::error("Invalid castling rights: Duplicate castling right");

            castlingRights[rightIndex] = rookSquare;
        }
    }

    if (ep != "-")
    {
        if (ep.size() != 2)
        {
            return Status::error("Invalid En Passant square: Expected coordinate notation");
        }

        int epFile = ep[0] - 'a';
        int epRank = ep[1] - '1';

        if (epFile < 0 || epFile >= 8 || (epRank != 2 && epRank != 5))
            return Status::error("Invalid En Passant square: Coordinate is out of range");

        Square epSquare = static_cast<Square>(epRank * 8 + epFile);

        if (getPiece(epSquare) != EMPTY)
            return Status::error("Invalid En Passant square: Target square is occupied");

        Square pawnSquare = static_cast<Square>(epSquare + (epRank == 2 ? 8 : -8));

        PColor pawnColor = epRank == 2 ? PColor::WHITE : PColor::BLACK;

        if (getPiece(pawnSquare) != makePiece(pawnColor, PType::PAWN))
            return Status::error("Invalid En Passant square: Expected pawn is missing");

        enPassantSquare = epSquare;
    }

    int hm = 0;

    if (!parseInt(halfmove, hm))
        return Status::error("Invalid Halfmove Clock: expected an integer");

    if (hm < 0 || hm > 65535)
    {
        return Status::error("Invalid Halfmove Clock: Out of range");
    }

    halfmoveClock = static_cast<uint16_t>(hm);

    if (sideToMove == PColor::BLACK)
        key ^= Zobrist::SIDE_TO_MOVE;

    for (int i = 0; i < 4; ++i)
    {
        if (castlingRights[i] != NO_SQUARE)
            key ^= Zobrist::CASTLING_RIGHTS[i][castlingRights[i]];
    }

    if (enPassantSquare != NO_SQUARE)
        key ^= Zobrist::EN_PASSANT_FILE[enPassantSquare & 7];

    return Status::success();
}