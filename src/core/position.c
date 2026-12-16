#include "position.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "attacks.h"
#include "movegen.h"

static const char PIECE_CHARS[] = "PNBRQKpnbrqk";

/* Castling rights that survive a move touching the given square. */
static uint8_t castling_mask(Square sq) {
    switch (sq) {
    case 0: return (uint8_t)~CASTLE_WHITE_QUEEN;
    case 4: return (uint8_t)~(CASTLE_WHITE_KING | CASTLE_WHITE_QUEEN);
    case 7: return (uint8_t)~CASTLE_WHITE_KING;
    case 56: return (uint8_t)~CASTLE_BLACK_QUEEN;
    case 60: return (uint8_t)~(CASTLE_BLACK_KING | CASTLE_BLACK_QUEEN);
    case 63: return (uint8_t)~CASTLE_BLACK_KING;
    default: return 0xFF;
    }
}

static void clear_position(Position *pos) {
    memset(pos, 0, sizeof *pos);
    for (int i = 0; i < 64; ++i)
        pos->board[i] = PIECE_NONE;
    pos->ep_square = SQUARE_NONE;
    pos->fullmove = 1;
}

static void put_piece(Position *pos, Piece piece, Square sq) {
    const Side side = piece_side(piece);
    const Bitboard bit = bb_square(sq);
    pos->board[sq] = piece;
    pos->pieces[side][piece_type(piece)] |= bit;
    pos->occupied[side] |= bit;
    pos->all |= bit;
}

static void remove_piece(Position *pos, Square sq) {
    const Piece piece = pos->board[sq];
    const Side side = piece_side(piece);
    const Bitboard bit = bb_square(sq);
    pos->board[sq] = PIECE_NONE;
    pos->pieces[side][piece_type(piece)] &= ~bit;
    pos->occupied[side] &= ~bit;
    pos->all &= ~bit;
}

static void move_piece(Position *pos, Square from, Square to) {
    const Piece piece = pos->board[from];
    remove_piece(pos, from);
    put_piece(pos, piece, to);
}

void position_set_startpos(Position *pos) {
    const bool ok = position_from_fen(pos, START_FEN);
    (void)ok; /* the start FEN is a compile-time constant */
}

Square position_king_square(const Position *pos, Side side) {
    const Bitboard king = pos->pieces[side][KING];
    return king ? bb_lsb(king) : SQUARE_NONE;
}

/* ------------------------------------------------------------------ FEN */

static bool parse_board(Position *pos, const char **cursor) {
    const char *s = *cursor;
    int file = 0, rank = 7;

    for (; *s && *s != ' '; ++s) {
        if (*s == '/') {
            if (file != 8 || rank == 0) return false;
            file = 0;
            --rank;
        } else if (*s >= '1' && *s <= '8') {
            file += *s - '0';
            if (file > 8) return false;
        } else {
            const char *found = strchr(PIECE_CHARS, *s);
            if (!found || file >= 8) return false;
            put_piece(pos, (Piece)(found - PIECE_CHARS), make_square(file, rank));
            ++file;
        }
    }
    if (rank != 0 || file != 8) return false;
    *cursor = s;
    return true;
}

static bool parse_castling(Position *pos, const char *s) {
    if (strcmp(s, "-") == 0) return true;
    for (; *s; ++s) {
        switch (*s) {
        case 'K': pos->castling |= CASTLE_WHITE_KING; break;
        case 'Q': pos->castling |= CASTLE_WHITE_QUEEN; break;
        case 'k': pos->castling |= CASTLE_BLACK_KING; break;
        case 'q': pos->castling |= CASTLE_BLACK_QUEEN; break;
        default: return false;
        }
    }
    return true;
}

/* Drops castling rights that do not match the king and rook placement. */
static void sanitize_castling(Position *pos) {
    const Piece wk = make_piece(SIDE_WHITE, KING), wr = make_piece(SIDE_WHITE, ROOK);
    const Piece bk = make_piece(SIDE_BLACK, KING), br = make_piece(SIDE_BLACK, ROOK);
    if (pos->board[4] != wk) pos->castling &= (uint8_t)~(CASTLE_WHITE_KING | CASTLE_WHITE_QUEEN);
    if (pos->board[7] != wr) pos->castling &= (uint8_t)~CASTLE_WHITE_KING;
    if (pos->board[0] != wr) pos->castling &= (uint8_t)~CASTLE_WHITE_QUEEN;
    if (pos->board[60] != bk) pos->castling &= (uint8_t)~(CASTLE_BLACK_KING | CASTLE_BLACK_QUEEN);
    if (pos->board[63] != br) pos->castling &= (uint8_t)~CASTLE_BLACK_KING;
    if (pos->board[56] != br) pos->castling &= (uint8_t)~CASTLE_BLACK_QUEEN;
}

bool position_from_fen(Position *pos, const char *fen) {
    char buf[FEN_MAX * 2];
    if (!fen || strlen(fen) >= sizeof buf) return false;
    strcpy(buf, fen);

    attacks_init();
    clear_position(pos);

    /* Split on whitespace into at most six fields. */
    char *fields[6] = {0};
    int count = 0;
    for (char *c = buf; *c;) {
        while (*c == ' ' || *c == '\t' || *c == '\r' || *c == '\n')
            *c++ = '\0';
        if (!*c) break;
        if (count == 6) return false; /* trailing garbage */
        fields[count++] = c;
        while (*c && *c != ' ' && *c != '\t' && *c != '\r' && *c != '\n')
            ++c;
    }
    if (count < 4) return false;

    const char *cursor = fields[0];
    if (!parse_board(pos, &cursor)) return false;

    if (strcmp(fields[1], "w") == 0)
        pos->side_to_move = SIDE_WHITE;
    else if (strcmp(fields[1], "b") == 0)
        pos->side_to_move = SIDE_BLACK;
    else
        return false;

    if (!parse_castling(pos, fields[2])) return false;
    sanitize_castling(pos);

    /* Both kings must exist exactly once and pawns cannot stand on the back ranks. */
    if (bb_popcount(pos->pieces[SIDE_WHITE][KING]) != 1 || bb_popcount(pos->pieces[SIDE_BLACK][KING]) != 1)
        return false;
    if ((pos->pieces[SIDE_WHITE][PAWN] | pos->pieces[SIDE_BLACK][PAWN]) & (BB_RANK_1 | BB_RANK_8))
        return false;

    /* En passant: keep the square only if the capture is actually available. */
    if (strcmp(fields[3], "-") != 0) {
        const char *e = fields[3];
        if (strlen(e) != 2 || e[0] < 'a' || e[0] > 'h' || (e[1] != '3' && e[1] != '6')) return false;
        const Square ep = make_square(e[0] - 'a', e[1] - '1');
        const Side us = pos->side_to_move;
        const bool rank_ok = (us == SIDE_WHITE) ? e[1] == '6' : e[1] == '3';
        const Square pawn_sq = ep + (us == SIDE_WHITE ? -8 : 8);
        if (!rank_ok || pos->board[pawn_sq] != make_piece(opposite(us), PAWN) || pos->board[ep] != PIECE_NONE)
            return false;
        if (pawn_attacks(opposite(us), ep) & pos->pieces[us][PAWN]) pos->ep_square = (int8_t)ep;
    }

    int halfmove = 0, fullmove = 1;
    if (count >= 5 && sscanf(fields[4], "%d", &halfmove) != 1) return false;
    if (count >= 6 && sscanf(fields[5], "%d", &fullmove) != 1) return false;
    if (halfmove < 0 || halfmove > 0xFFFF || fullmove < 1 || fullmove > 0xFFFF) return false;
    pos->halfmove = (uint16_t)halfmove;
    pos->fullmove = (uint16_t)fullmove;

    /* The side that just moved cannot have left its king capturable. */
    if (is_square_attacked(pos, position_king_square(pos, opposite(pos->side_to_move)), pos->side_to_move))
        return false;
    return true;
}

void position_to_fen(const Position *pos, char *out, size_t size) {
    char buf[FEN_MAX];
    size_t n = 0;

    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const Piece p = pos->board[make_square(file, rank)];
            if (p == PIECE_NONE) {
                ++empty;
                continue;
            }
            if (empty) buf[n++] = (char)('0' + empty);
            empty = 0;
            buf[n++] = PIECE_CHARS[p];
        }
        if (empty) buf[n++] = (char)('0' + empty);
        if (rank) buf[n++] = '/';
    }
    buf[n] = '\0';

    char castling[5] = "";
    if (pos->castling & CASTLE_WHITE_KING) strcat(castling, "K");
    if (pos->castling & CASTLE_WHITE_QUEEN) strcat(castling, "Q");
    if (pos->castling & CASTLE_BLACK_KING) strcat(castling, "k");
    if (pos->castling & CASTLE_BLACK_QUEEN) strcat(castling, "q");

    char ep[3] = "-";
    if (pos->ep_square != SQUARE_NONE) {
        ep[0] = (char)('a' + square_file(pos->ep_square));
        ep[1] = (char)('1' + square_rank(pos->ep_square));
        ep[2] = '\0';
    }

    snprintf(out, size, "%s %c %s %s %u %u", buf, pos->side_to_move == SIDE_WHITE ? 'w' : 'b',
             castling[0] ? castling : "-", ep, pos->halfmove, pos->fullmove);
}

/* ----------------------------------------------------------- Make move */

void position_make_move(Position *pos, Move m) {
    attacks_init();

    const Side us = pos->side_to_move, them = opposite(us);
    const Piece moving = pos->board[m.from];
    const bool resets_clock = piece_type(moving) == PAWN || (m.flags & MOVE_CAPTURE);

    pos->ep_square = SQUARE_NONE;

    if (m.flags & MOVE_EN_PASSANT)
        remove_piece(pos, m.to + (us == SIDE_WHITE ? -8 : 8));
    else if (m.flags & MOVE_CAPTURE)
        remove_piece(pos, m.to);

    move_piece(pos, m.from, m.to);

    if (m.promotion != PIECE_TYPE_NONE) {
        remove_piece(pos, m.to);
        put_piece(pos, make_piece(us, (PieceType)m.promotion), m.to);
    }

    if (m.flags & MOVE_CASTLE_KING)
        move_piece(pos, m.to + 1, m.to - 1);
    else if (m.flags & MOVE_CASTLE_QUEEN)
        move_piece(pos, m.to - 2, m.to + 1);

    if (m.flags & MOVE_DOUBLE_PUSH) {
        const Square ep = (m.from + m.to) / 2;
        if (pawn_attacks(us, ep) & pos->pieces[them][PAWN]) pos->ep_square = (int8_t)ep;
    }

    pos->castling &= castling_mask(m.from) & castling_mask(m.to);
    pos->halfmove = resets_clock ? 0 : (uint16_t)(pos->halfmove + 1);
    if (us == SIDE_BLACK) ++pos->fullmove;
    pos->side_to_move = them;
}

/* ------------------------------------------------------ Position queries */

bool position_same_state(const Position *a, const Position *b) {
    return a->side_to_move == b->side_to_move && a->castling == b->castling && a->ep_square == b->ep_square &&
           memcmp(a->board, b->board, sizeof a->board) == 0;
}

bool position_insufficient_material(const Position *pos) {
    const Bitboard heavy = pos->pieces[SIDE_WHITE][PAWN] | pos->pieces[SIDE_BLACK][PAWN] |
                           pos->pieces[SIDE_WHITE][ROOK] | pos->pieces[SIDE_BLACK][ROOK] |
                           pos->pieces[SIDE_WHITE][QUEEN] | pos->pieces[SIDE_BLACK][QUEEN];
    if (heavy) return false;

    const Bitboard knights = pos->pieces[SIDE_WHITE][KNIGHT] | pos->pieces[SIDE_BLACK][KNIGHT];
    const Bitboard bishops = pos->pieces[SIDE_WHITE][BISHOP] | pos->pieces[SIDE_BLACK][BISHOP];
    if (bb_popcount(knights | bishops) <= 1) return true;

    /* Only bishops left, all on squares of one colour. */
    return knights == 0 && ((bishops & BB_DARK_SQUARES) == 0 || (bishops & ~BB_DARK_SQUARES) == 0);
}
