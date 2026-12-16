/* Command line perft / divide tool: chess-perft [--fen "<fen>"] [--divide] <depth> */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "movegen.h"
#include "notation.h"

static void usage(const char *argv0) {
    fprintf(stderr, "usage: %s [--fen \"<fen>\"] [--divide] <depth>\n", argv0);
}

int main(int argc, char **argv) {
    const char *fen = START_FEN;
    bool divide = false;
    int depth = -1;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--fen") == 0 && i + 1 < argc)
            fen = argv[++i];
        else if (strcmp(argv[i], "--divide") == 0)
            divide = true;
        else if ((depth = atoi(argv[i])) < 1) {
            usage(argv[0]);
            return 2;
        }
    }
    if (depth < 1) {
        usage(argv[0]);
        return 2;
    }

    Position pos;
    if (!position_from_fen(&pos, fen)) {
        fprintf(stderr, "invalid FEN: %s\n", fen);
        return 2;
    }

    const clock_t start = clock();
    uint64_t total = 0;
    if (divide) {
        MoveList list;
        generate_legal_moves(&pos, &list);
        for (int i = 0; i < list.count; ++i) {
            Position next = pos;
            position_make_move(&next, list.moves[i]);
            const uint64_t n = perft(&next, depth - 1);
            char uci[8];
            move_to_uci(list.moves[i], uci);
            printf("%s: %" PRIu64 "\n", uci, n);
            total += n;
        }
    } else {
        total = perft(&pos, depth);
    }

    const double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("\nnodes: %" PRIu64 "\ntime:  %.3f s (%.1f Mnps)\n", total, seconds,
           seconds > 0 ? (double)total / seconds / 1e6 : 0.0);
    return 0;
}
