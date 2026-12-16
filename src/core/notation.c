#include "notation.h"

#include <string.h>

#include "movegen.h"

static const char PIECE_LETTERS[] = "PNBRQK";
static const char PROMOTION_LETTERS[] = "pnbrqk";

void move_to_uci(Move m, char out[UCI_MAX]) {
    out[0] = (char)('a' + square_file(m.from));
    out[1] = (char)('1' + square_rank(m.from));
    out[2] = (char)('a' + square_file(m.to));
    out[3] = (char)('1' + square_rank(m.to));
    out[4] = m.promotion == PIECE_TYPE_NONE ? '\0' : PROMOTION_LETTERS[m.promotion];
    out[5] = '\0';
}

bool move_from_uci(const Position *pos, const char *uci, Move *out) {
    MoveList list;
    generate_legal_moves(pos, &list);

    for (int i = 0; i < list.count; ++i) {
        char candidate[UCI_MAX];
        move_to_uci(list.moves[i], candidate);
        if (strcmp(candidate, uci) == 0) {
            *out = list.moves[i];
            return true;
        }
    }
    return false;
}

static char *copy_text(char *dst, const char *src) {
    while (*src)
        *dst++ = *src++;
    return dst;
}

void move_to_san(const Position *pos, Move m, char out[SAN_MAX]) {
    char *p = out;
    const PieceType type = piece_type(pos->board[m.from]);
    const bool capture = (m.flags & MOVE_CAPTURE) != 0;

    if (m.flags & MOVE_CASTLE_KING) {
        p = copy_text(p, "O-O");
    } else if (m.flags & MOVE_CASTLE_QUEEN) {
        p = copy_text(p, "O-O-O");
    } else {
        if (type == PAWN) {
            if (capture) *p++ = (char)('a' + square_file(m.from));
        } else {
            *p++ = PIECE_LETTERS[type];

            /* Disambiguate against other pieces of the same type that can reach `to`. */
            MoveList list;
            generate_legal_moves(pos, &list);
            bool ambiguous = false, same_file = false, same_rank = false;
            for (int i = 0; i < list.count; ++i) {
                const Move o = list.moves[i];
                if (o.to != m.to || o.from == m.from || piece_type(pos->board[o.from]) != type) continue;
                ambiguous = true;
                if (square_file(o.from) == square_file(m.from)) same_file = true;
                if (square_rank(o.from) == square_rank(m.from)) same_rank = true;
            }
            if (ambiguous) {
                if (!same_file)
                    *p++ = (char)('a' + square_file(m.from));
                else if (!same_rank)
                    *p++ = (char)('1' + square_rank(m.from));
                else {
                    *p++ = (char)('a' + square_file(m.from));
                    *p++ = (char)('1' + square_rank(m.from));
                }
            }
        }
        if (capture) *p++ = 'x';
        *p++ = (char)('a' + square_file(m.to));
        *p++ = (char)('1' + square_rank(m.to));
        if (m.promotion != PIECE_TYPE_NONE) {
            *p++ = '=';
            *p++ = PIECE_LETTERS[m.promotion];
        }
    }

    Position after = *pos;
    position_make_move(&after, m);
    if (position_in_check(&after)) {
        MoveList replies;
        *p++ = generate_legal_moves(&after, &replies) == 0 ? '#' : '+';
    }
    *p = '\0';
}
