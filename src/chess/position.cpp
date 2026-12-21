#include "position.h"
#include <charconv>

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

    clearEnPassant();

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
        case MovePacker::Flag::CASTLE_KINGSIDE:
        {
            Square rook = sideToMove == PColor::WHITE ? 7 : 63;
            move(rook, end - 1);
            break;
        }
        case MovePacker::Flag::CASTLE_QUEENSIDE:
        {
            Square rook = sideToMove == PColor::WHITE ? 0 : 56;
            move(rook, end + 1);
            break;
        }
    }

    if (MovePacker::isPromotion(flag))
    {
        remove(end);
        add(makePiece(sideToMove, MovePacker::promotedPiece(flag)), end);
    }

    PType type = getType(piece);

    if (type == PType::KING)
    {
        clearCastlingRights(sideToMove == PColor::WHITE ? WHITE_KINGSIDE | WHITE_QUEENSIDE : BLACK_KINGSIDE | BLACK_QUEENSIDE);
    }

    if (type == PType::ROOK)
    {
        if (start == 0) clearCastlingRights(WHITE_QUEENSIDE);
        if (start == 7) clearCastlingRights(WHITE_KINGSIDE);
        if (start == 56) clearCastlingRights(BLACK_QUEENSIDE);
        if (start == 63) clearCastlingRights(BLACK_KINGSIDE);
    }

    if (info.capturedPiece != EMPTY && getType(info.capturedPiece) == PType::ROOK)
    {
        if (end == 0) clearCastlingRights(WHITE_QUEENSIDE);
        if (end == 7) clearCastlingRights(WHITE_KINGSIDE);
        if (end == 56) clearCastlingRights(BLACK_QUEENSIDE);
        if (end == 63) clearCastlingRights(BLACK_KINGSIDE);
    }

    // halfmove clock

    if (getType(piece) == PType::PAWN || info.capturedPiece != EMPTY)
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

    // undo special moves first
    switch (flag)
    {
        case MovePacker::Flag::EN_PASSANT:
        {
            add(undo.capturedPiece, end + (sideToMove == PColor::WHITE ? -8 : 8));
            break;
        }
        case MovePacker::Flag::CASTLE_KINGSIDE:
        {
            Square rook = sideToMove == PColor::WHITE ? 7 : 63;
            move(end - 1, rook);
            break;
        }
        case MovePacker::Flag::CASTLE_QUEENSIDE:
        {
            Square rook = sideToMove == PColor::WHITE ? 0 : 56;
            move(end + 1, rook);
            break;
        }
    }

    // undo main move
    if (MovePacker::isPromotion(flag))
    {
        remove(end);
        add(makePiece(sideToMove, PType::PAWN), start);
    }
    else
    {
        move(end, start);
    }

    // undo captures
    if (undo.capturedPiece != EMPTY && flag != MovePacker::Flag::EN_PASSANT)
        add(undo.capturedPiece, end);

    key = undo.key; // i mean technically theoretically this would completely restore the old hash, but just as a safeguard
    castlingRights = undo.castlingRights;
    enPassantSquare = undo.enPassantSquare;
    halfmoveClock = undo.halfmoveClock;
}

// a bunch of lower level functions that modify the board states and zobrist keys

void Position::add(Piece piece, Square sq)
{
    Bitboard bb = square_bb(sq);

    pieceBB[piece] |= bb;
    mailbox[sq] = piece;
    occupied[static_cast<int>(getColor(piece)) / 8] |= bb;

    key ^= Zobrist::PIECE_KEYS[piece][sq];

    if (getType(piece) == PType::KING)
        kingSquare[static_cast<int>(getColor(piece)) / 8] = sq;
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

    if (getType(mailbox[start]) == PType::KING)
        kingSquare[static_cast<int>(sideToMove) / 8] = end;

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
    sideToMove = (sideToMove == PColor::WHITE) ? PColor::BLACK : PColor::WHITE;
}

void Position::clearCastlingRights(uint8_t rights)
{
    key ^= Zobrist::CASTLING_RIGHTS[castlingRights];
    castlingRights &= ~rights;
    key ^= Zobrist::CASTLING_RIGHTS[castlingRights];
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
    auto[ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), result);

    return ec == std::errc{} && ptr == str.data() + str.size();
}

Status Position::constructPosition(std::string_view fen)
{
    // let's clear everything first

    for (int i = 0; i < 14; ++i)
        pieceBB[i] = 0;

    for (int i = 0; i < 64; ++i)
        mailbox[i] = EMPTY;

    occupied[0] = 0;
    occupied[1] = 0;

    key = 0;
    castlingRights = 0;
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

    for (int i = 0; i < pieces.size(); ++i)
    {
        if (pieces[i] == '/')
        {
            if (file != 8)
                return Status::error("Invalid piece placement: Rank does not contain exactly 8 squares");

            file = 0;

            if (rank == 0)
                return Status::error("Invalid piece placement: Too many ranks");

            --rank;
        }
        else if (std::isdigit(static_cast<unsigned char>(pieces[i])))
        {
            int dig = pieces[i] - '0';

            if (dig < 1 || dig > 8 || file + dig > 8)
                return Status::error("Invalid piece placement: Invalid empty-square count");

            file += dig;
        }
        else
        {
            Piece toadd;

            switch (pieces[i])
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

            if (toadd == makePiece(PColor::WHITE, PType::KING)) ++whiteKings;
            if (toadd == makePiece(PColor::BLACK, PType::KING)) ++blackKings;

            if (file > 7)
                return Status::error("Invalid piece placement: Rank exceeds 8 squares");

            add(toadd, rank * 8 + file);
            ++file;
        }
    }

    if (rank != 0 || file != 8)
        return Status::error("Invalid piece placement: Incomplete board description");

    if (whiteKings != 1)
        return Status::error("Invalid piece placement: Position must contain exactly one white king");

    if (blackKings != 1)
        return Status::error("Invalid piece placement: Position must contain exactly one black king");

    // active color

    if (side == "w")
        sideToMove = PColor::WHITE;
    else if (side == "b")
        sideToMove = PColor::BLACK;
    else
        return Status::error("Invalid active color: Expected 'w' or 'b'");

    // castling rights

    if (castling != "-")
    {
        int previousPriority = 0;

        for (char c : castling)
        {
            int priority = 0;

            switch (c)
            {
                case 'K': priority = 1; break;
                case 'Q': priority = 2; break;
                case 'k': priority = 3; break;
                case 'q': priority = 4; break;
                default:
                    return Status::error("Invalid castling rights character");
            }

            if (priority <= previousPriority)
                return Status::error("Invalid castling rights: duplicate or incorrectly ordered rights");

            previousPriority = priority;
        }

        for (char c : castling)
        {
            switch (c)
            {
                case 'K': castlingRights |= WHITE_KINGSIDE; break;
                case 'Q': castlingRights |= WHITE_QUEENSIDE; break;
                case 'k': castlingRights |= BLACK_KINGSIDE; break;
                case 'q': castlingRights |= BLACK_QUEENSIDE; break;
            }
        }
    }

    // en passant

    if (ep != "-")
    {
        if (ep.size() != 2)
            return Status::error("Invalid En Passant square: Expected coordinate notation");

        int file = ep[0] - 'a';
        int rank = ep[1] - '1';

        if (file < 0 || file >= 8 || (rank != 2 && rank != 5))
            return Status::error("Invalid En Passant square: Coordinate is out of range");

        Square epSquare = static_cast<Square>(rank * 8 + file);

        if (getPiece(epSquare) != EMPTY)
            return Status::error("Invalid En Passant square: Target square is occupied");

        Square pawnSquare = static_cast<Square>(epSquare + (rank == 2 ? 8 : -8));

        PColor pawnColor = rank == 2 ? PColor::WHITE : PColor::BLACK;

        if (getPiece(pawnSquare) != makePiece(pawnColor, PType::PAWN))
            return Status::error("Invalid En Passant square: Expected pawn is missing");

        enPassantSquare = epSquare;
    }

    // halfmove clock

    int hm = 0;

    if (!parseInt(halfmove, hm))
        return Status::error("Invalid Halfmove Clock: expected an integer");

    if (hm < 0)
        return Status::error("Invalid Halfmove Clock: Cannot be negative");

    halfmoveClock = static_cast<uint16_t>(hm);

    // update zobrist key

    if (sideToMove == PColor::BLACK)
        key ^= Zobrist::SIDE_TO_MOVE;

    key ^= Zobrist::CASTLING_RIGHTS[castlingRights];

    if (enPassantSquare != NO_SQUARE)
        key ^= Zobrist::EN_PASSANT_FILE[enPassantSquare & 7];

    return Status::success();
}