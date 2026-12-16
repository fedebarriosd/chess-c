/* Move generator validation against published perft node counts. */
#include <stdio.h>

#include "check.h"
#include "movegen.h"

typedef struct {
    const char *name;
    const char *fen;
    int depth;
    unsigned long long nodes[6]; /* nodes[d - 1] for d = 1..depth */
} PerftCase;

static const PerftCase CASES[] = {
    {"start position", START_FEN, 5, {20, 400, 8902, 197281, 4865609}},
    {"kiwipete",
     "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
     4,
     {48, 2039, 97862, 4085603}},
    {"endgame with pins and en passant",
     "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
     5,
     {14, 191, 2812, 43238, 674624}},
    {"promotions and castling (white)",
     "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
     4,
     {6, 264, 9467, 422333}},
    {"promotions and castling (black)",
     "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1",
     4,
     {6, 264, 9467, 422333}},
    {"discovered checks and promotion",
     "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
     4,
     {44, 1486, 62379, 2103487}},
    {"middlegame",
     "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
     4,
     {46, 2079, 89890, 3894594}},
};

int main(void) {
    for (size_t i = 0; i < sizeof CASES / sizeof CASES[0]; ++i) {
        const PerftCase *c = &CASES[i];
        Position pos;
        if (!position_from_fen(&pos, c->fen)) {
            fprintf(stderr, "cannot parse FEN for case \"%s\"\n", c->name);
            return 1;
        }
        for (int d = 1; d <= c->depth; ++d) {
            const unsigned long long got = perft(&pos, d);
            if (got != c->nodes[d - 1]) {
                fprintf(stderr, "%s, depth %d: got %llu, expected %llu\n", c->name, d, got, c->nodes[d - 1]);
                ++g_failures;
            }
        }
        printf("ok  %s (depth %d)\n", c->name, c->depth);
    }
    return TEST_RESULT();
}
