#ifndef CHESS_ATTACKS_H
#define CHESS_ATTACKS_H

#include "bitboard.h"
#include "types.h"

/*
 * Pre-computed attack tables. attacks_init() is idempotent and is invoked
 * automatically by the position and move generation entry points, so callers
 * only need it when using the accessors below directly.
 */
void attacks_init(void);

extern Bitboard g_pawn_attacks[2][64];
extern Bitboard g_knight_attacks[64];
extern Bitboard g_king_attacks[64];
extern Bitboard g_ray[8][64];

static inline Bitboard pawn_attacks(Side side, Square sq) {
    return g_pawn_attacks[side][sq];
}
static inline Bitboard knight_attacks(Square sq) {
    return g_knight_attacks[sq];
}
static inline Bitboard king_attacks(Square sq) {
    return g_king_attacks[sq];
}

/* Ray directions, ordered so that indices 0, 1, 2 and 7 increase the square index. */
enum { DIR_N, DIR_NE, DIR_E, DIR_SE, DIR_S, DIR_SW, DIR_W, DIR_NW };

static inline Bitboard ray_attacks(int dir, Square sq, Bitboard occupied) {
    Bitboard ray = g_ray[dir][sq];
    Bitboard blockers = ray & occupied;
    if (blockers) {
        const bool positive = dir <= DIR_E || dir == DIR_NW;
        ray ^= g_ray[dir][positive ? bb_lsb(blockers) : bb_msb(blockers)];
    }
    return ray;
}

static inline Bitboard bishop_attacks(Square sq, Bitboard occupied) {
    return ray_attacks(DIR_NE, sq, occupied) | ray_attacks(DIR_NW, sq, occupied) |
           ray_attacks(DIR_SE, sq, occupied) | ray_attacks(DIR_SW, sq, occupied);
}

static inline Bitboard rook_attacks(Square sq, Bitboard occupied) {
    return ray_attacks(DIR_N, sq, occupied) | ray_attacks(DIR_E, sq, occupied) |
           ray_attacks(DIR_S, sq, occupied) | ray_attacks(DIR_W, sq, occupied);
}

static inline Bitboard queen_attacks(Square sq, Bitboard occupied) {
    return bishop_attacks(sq, occupied) | rook_attacks(sq, occupied);
}

#endif /* CHESS_ATTACKS_H */
