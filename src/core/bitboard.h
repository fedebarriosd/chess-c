#ifndef CHESS_BITBOARD_H
#define CHESS_BITBOARD_H

#include <stdint.h>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

typedef uint64_t Bitboard;

#define BB_FILE_A       0x0101010101010101ULL
#define BB_FILE_H       0x8080808080808080ULL
#define BB_RANK_1       0x00000000000000FFULL
#define BB_RANK_3       0x0000000000FF0000ULL
#define BB_RANK_6       0x0000FF0000000000ULL
#define BB_RANK_8       0xFF00000000000000ULL
#define BB_DARK_SQUARES 0x55AA55AA55AA55AAULL /* a1 is a dark square */

static inline Bitboard bb_square(int sq) {
    return 1ULL << sq;
}

static inline int bb_popcount(Bitboard b) {
#if defined(_MSC_VER)
    return (int)__popcnt64(b);
#else
    return __builtin_popcountll(b);
#endif
}

/* Index of the least significant set bit. `b` must be non-zero. */
static inline int bb_lsb(Bitboard b) {
#if defined(_MSC_VER)
    unsigned long i;
    _BitScanForward64(&i, b);
    return (int)i;
#else
    return __builtin_ctzll(b);
#endif
}

/* Index of the most significant set bit. `b` must be non-zero. */
static inline int bb_msb(Bitboard b) {
#if defined(_MSC_VER)
    unsigned long i;
    _BitScanReverse64(&i, b);
    return (int)i;
#else
    return 63 - __builtin_clzll(b);
#endif
}

/* Removes and returns the least significant set bit. `*b` must be non-zero. */
static inline int bb_pop_lsb(Bitboard *b) {
    int sq = bb_lsb(*b);
    *b &= *b - 1;
    return sq;
}

#endif /* CHESS_BITBOARD_H */
