#include "movegen.h"

#include "attacks.h"

/*
 * Attack test against an arbitrary occupancy, ignoring the pieces in `removed`.
 * This lets the legality check evaluate a move without actually making it.
 */
static bool attacked_with(const Position *pos, Square sq, Side by, Bitboard occ, Bitboard removed) {
    const Bitboard *theirs = pos->pieces[by];
    const Bitboard diagonal = (theirs[BISHOP] | theirs[QUEEN]) & ~removed;
    const Bitboard straight = (theirs[ROOK] | theirs[QUEEN]) & ~removed;

    return (pawn_attacks(opposite(by), sq) & theirs[PAWN] & ~removed) ||
           (knight_attacks(sq) & theirs[KNIGHT] & ~removed) || (king_attacks(sq) & theirs[KING]) ||
           (bishop_attacks(sq, occ) & diagonal) || (rook_attacks(sq, occ) & straight);
}

bool is_square_attacked(const Position *pos, Square sq, Side by) {
    attacks_init();
    return attacked_with(pos, sq, by, pos->all, 0);
}

bool position_in_check(const Position *pos) {
    const Square king = position_king_square(pos, pos->side_to_move);
    return king != SQUARE_NONE && is_square_attacked(pos, king, opposite(pos->side_to_move));
}

/* Would the side to move leave its own king attacked after playing `m`? */
static bool leaves_king_attacked(const Position *pos, Move m) {
    const Side us = pos->side_to_move, them = opposite(us);
    Bitboard occ = (pos->all ^ bb_square(m.from)) | bb_square(m.to);
    Bitboard captured = 0;

    if (m.flags & MOVE_EN_PASSANT) {
        captured = bb_square(m.to + (us == SIDE_WHITE ? -8 : 8));
        occ &= ~captured;
    } else if (m.flags & MOVE_CAPTURE) {
        captured = bb_square(m.to);
    }

    const Square king = piece_type(pos->board[m.from]) == KING ? m.to : position_king_square(pos, us);
    return attacked_with(pos, king, them, occ, captured);
}

static void push(MoveList *list, Square from, Square to, uint8_t flags, PieceType promo) {
    list->moves[list->count++] = make_move(from, to, flags, promo);
}

static void push_pawn_move(MoveList *list, Square from, Square to, uint8_t flags, Bitboard promo_rank) {
    if (bb_square(to) & promo_rank) {
        static const PieceType order[4] = {QUEEN, ROOK, BISHOP, KNIGHT};
        for (int i = 0; i < 4; ++i)
            push(list, from, to, flags, order[i]);
    } else {
        push(list, from, to, flags, PIECE_TYPE_NONE);
    }
}

static void gen_pawn_moves(const Position *pos, MoveList *list) {
    const Side us = pos->side_to_move, them = opposite(us);
    const Bitboard empty = ~pos->all;
    const Bitboard enemies = pos->occupied[them];
    const Bitboard promo_rank = us == SIDE_WHITE ? BB_RANK_8 : BB_RANK_1;
    const Bitboard double_rank = us == SIDE_WHITE ? BB_RANK_3 : BB_RANK_6;
    const int up = us == SIDE_WHITE ? 8 : -8;
    const Bitboard pawns = pos->pieces[us][PAWN];

    Bitboard single = (us == SIDE_WHITE ? pawns << 8 : pawns >> 8) & empty;
    Bitboard dbl = (us == SIDE_WHITE ? (single & double_rank) << 8 : (single & double_rank) >> 8) & empty;

    for (Bitboard b = single; b;) {
        const Square to = bb_pop_lsb(&b);
        push_pawn_move(list, to - up, to, MOVE_QUIET, promo_rank);
    }
    for (Bitboard b = dbl; b;) {
        const Square to = bb_pop_lsb(&b);
        push(list, to - 2 * up, to, MOVE_DOUBLE_PUSH, PIECE_TYPE_NONE);
    }

    for (Bitboard b = pawns; b;) {
        const Square from = bb_pop_lsb(&b);
        for (Bitboard caps = pawn_attacks(us, from) & enemies; caps;) {
            push_pawn_move(list, from, bb_pop_lsb(&caps), MOVE_CAPTURE, promo_rank);
        }
        if (pos->ep_square != SQUARE_NONE && (pawn_attacks(us, from) & bb_square(pos->ep_square))) {
            push(list, from, pos->ep_square, MOVE_CAPTURE | MOVE_EN_PASSANT, PIECE_TYPE_NONE);
        }
    }
}

static void gen_piece_moves(const Position *pos, MoveList *list, PieceType type) {
    const Side us = pos->side_to_move;
    const Bitboard own = pos->occupied[us], enemies = pos->occupied[opposite(us)];

    for (Bitboard pieces = pos->pieces[us][type]; pieces;) {
        const Square from = bb_pop_lsb(&pieces);
        Bitboard targets;
        switch (type) {
        case KNIGHT: targets = knight_attacks(from); break;
        case BISHOP: targets = bishop_attacks(from, pos->all); break;
        case ROOK: targets = rook_attacks(from, pos->all); break;
        case QUEEN: targets = queen_attacks(from, pos->all); break;
        default: targets = king_attacks(from); break;
        }
        for (targets &= ~own; targets;) {
            const Square to = bb_pop_lsb(&targets);
            push(list, from, to, (enemies & bb_square(to)) ? MOVE_CAPTURE : MOVE_QUIET, PIECE_TYPE_NONE);
        }
    }
}

static void gen_castling(const Position *pos, MoveList *list) {
    const Side us = pos->side_to_move, them = opposite(us);
    const int base = us == SIDE_WHITE ? 0 : 56;
    const uint8_t king_right = us == SIDE_WHITE ? CASTLE_WHITE_KING : CASTLE_BLACK_KING;
    const uint8_t queen_right = us == SIDE_WHITE ? CASTLE_WHITE_QUEEN : CASTLE_BLACK_QUEEN;
    const Square e = base + 4;

    if (!(pos->castling & (king_right | queen_right)) || is_square_attacked(pos, e, them)) return;

    if ((pos->castling & king_right) && !(pos->all & (bb_square(e + 1) | bb_square(e + 2))) &&
        !is_square_attacked(pos, e + 1, them) && !is_square_attacked(pos, e + 2, them)) {
        push(list, e, e + 2, MOVE_CASTLE_KING, PIECE_TYPE_NONE);
    }
    if ((pos->castling & queen_right) &&
        !(pos->all & (bb_square(e - 1) | bb_square(e - 2) | bb_square(e - 3))) &&
        !is_square_attacked(pos, e - 1, them) && !is_square_attacked(pos, e - 2, them)) {
        push(list, e, e - 2, MOVE_CASTLE_QUEEN, PIECE_TYPE_NONE);
    }
}

int generate_legal_moves(const Position *pos, MoveList *out) {
    attacks_init();

    MoveList pseudo;
    pseudo.count = 0;
    gen_pawn_moves(pos, &pseudo);
    gen_piece_moves(pos, &pseudo, KNIGHT);
    gen_piece_moves(pos, &pseudo, BISHOP);
    gen_piece_moves(pos, &pseudo, ROOK);
    gen_piece_moves(pos, &pseudo, QUEEN);
    gen_piece_moves(pos, &pseudo, KING);
    gen_castling(pos, &pseudo);

    out->count = 0;
    for (int i = 0; i < pseudo.count; ++i) {
        if (!leaves_king_attacked(pos, pseudo.moves[i])) out->moves[out->count++] = pseudo.moves[i];
    }
    return out->count;
}

int generate_legal_moves_from(const Position *pos, Square from, MoveList *out) {
    MoveList all;
    generate_legal_moves(pos, &all);

    out->count = 0;
    for (int i = 0; i < all.count; ++i) {
        if (all.moves[i].from == from) out->moves[out->count++] = all.moves[i];
    }
    return out->count;
}

uint64_t perft(const Position *pos, int depth) {
    if (depth <= 0) return 1;

    MoveList list;
    generate_legal_moves(pos, &list);
    if (depth == 1) return (uint64_t)list.count;

    uint64_t nodes = 0;
    for (int i = 0; i < list.count; ++i) {
        Position next = *pos;
        position_make_move(&next, list.moves[i]);
        nodes += perft(&next, depth - 1);
    }
    return nodes;
}
