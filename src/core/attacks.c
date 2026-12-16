#include "attacks.h"

Bitboard g_pawn_attacks[2][64];
Bitboard g_knight_attacks[64];
Bitboard g_king_attacks[64];
Bitboard g_ray[8][64];

static bool s_ready = false;

static const int DIR_DFILE[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static const int DIR_DRANK[8] = {1, 1, 0, -1, -1, -1, 0, 1};
static const int KNIGHT_DFILE[8] = {1, 2, 2, 1, -1, -2, -2, -1};
static const int KNIGHT_DRANK[8] = {2, 1, -1, -2, -2, -1, 1, 2};

static bool on_board(int file, int rank) {
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

void attacks_init(void) {
    if (s_ready) return;

    for (Square sq = 0; sq < 64; ++sq) {
        const int file = square_file(sq), rank = square_rank(sq);

        for (int d = 0; d < 8; ++d) {
            Bitboard ray = 0;
            for (int f = file + DIR_DFILE[d], r = rank + DIR_DRANK[d]; on_board(f, r);
                 f += DIR_DFILE[d], r += DIR_DRANK[d]) {
                ray |= bb_square(make_square(f, r));
            }
            g_ray[d][sq] = ray;
        }

        Bitboard knight = 0, king = 0;
        for (int i = 0; i < 8; ++i) {
            if (on_board(file + KNIGHT_DFILE[i], rank + KNIGHT_DRANK[i]))
                knight |= bb_square(make_square(file + KNIGHT_DFILE[i], rank + KNIGHT_DRANK[i]));
            if (on_board(file + DIR_DFILE[i], rank + DIR_DRANK[i]))
                king |= bb_square(make_square(file + DIR_DFILE[i], rank + DIR_DRANK[i]));
        }
        g_knight_attacks[sq] = knight;
        g_king_attacks[sq] = king;

        for (int side = 0; side < 2; ++side) {
            const int r = rank + (side == SIDE_WHITE ? 1 : -1);
            Bitboard pawn = 0;
            if (on_board(file - 1, r)) pawn |= bb_square(make_square(file - 1, r));
            if (on_board(file + 1, r)) pawn |= bb_square(make_square(file + 1, r));
            g_pawn_attacks[side][sq] = pawn;
        }
    }
    s_ready = true;
}
