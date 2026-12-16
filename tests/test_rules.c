/* FEN handling, notation and game-level rules. */
#include <stdio.h>

#include "check.h"
#include "game.h"
#include "movegen.h"

static Move uci(const Position *pos, const char *text) {
    Move m = {0};
    if (!move_from_uci(pos, text, &m)) fprintf(stderr, "illegal test move %s\n", text);
    CHECK(move_from_uci(pos, text, &m));
    return m;
}

static void play_all(Game *g, const char *moves) {
    char buf[256];
    snprintf(buf, sizeof buf, "%s", moves);
    for (char *tok = buf, *end; *tok; tok = end) {
        while (*tok == ' ')
            ++tok;
        end = tok;
        while (*end && *end != ' ')
            ++end;
        const char saved = *end;
        *end = '\0';
        if (!*tok) break;
        CHECK(game_play(g, uci(game_position(g), tok)));
        *end = saved;
    }
}

static void test_fen(void) {
    char fen[FEN_MAX];
    Position pos;

    CHECK(position_from_fen(&pos, START_FEN));
    position_to_fen(&pos, fen, sizeof fen);
    CHECK_STR(fen, START_FEN);

    const char *positions[] = {
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "rnbqkbnr/ppp1pppp/8/3pP3/8/8/PPPP1PPP/RNBQKBNR w KQkq d6 0 3",
        "8/8/8/4k3/8/8/4P3/4K3 b - - 12 40",
    };
    for (size_t i = 0; i < sizeof positions / sizeof positions[0]; ++i) {
        CHECK(position_from_fen(&pos, positions[i]));
        position_to_fen(&pos, fen, sizeof fen);
        CHECK_STR(fen, positions[i]);
    }

    /* An en passant square nobody can capture on is normalised away. */
    CHECK(position_from_fen(&pos, "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));
    CHECK(pos.ep_square == SQUARE_NONE);

    CHECK(!position_from_fen(&pos, ""));
    CHECK(!position_from_fen(&pos, "8/8/8/8/8/8/8/8 w - - 0 1")); /* no kings */
    CHECK(
        !position_from_fen(&pos, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBN w KQkq - 0 1")); /* short rank */
    CHECK(!position_from_fen(&pos, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1"));
    CHECK(!position_from_fen(&pos, "4k3/8/8/8/8/8/8/4K2R w K - 0 1 extra"));
    CHECK(!position_from_fen(&pos, "4k3/4R3/8/8/8/8/8/4K3 w - - 0 1")); /* black king capturable */
}

static void test_san(void) {
    Game g;
    CHECK(game_init(&g, NULL));
    play_all(&g, "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7");
    const char *expected[] = {"e4", "e5", "Nf3", "Nc6", "Bb5", "a6", "Ba4", "Nf6", "O-O", "Be7"};
    for (int i = 0; i < 10; ++i)
        CHECK_STR(g.history[i].san, expected[i]);
    game_free(&g);

    /* Two knights can reach d2; the file disambiguates. Captures use 'x'. */
    CHECK(game_init(&g, "4k3/8/8/8/8/5N2/8/1N2K3 w - - 0 1"));
    play_all(&g, "b1d2");
    CHECK_STR(g.history[0].san, "Nbd2");
    game_free(&g);

    CHECK(game_init(&g, "4k3/8/8/8/8/8/8/R3K2R w KQ - 0 1"));
    play_all(&g, "e1c1");
    CHECK_STR(g.history[0].san, "O-O-O");
    game_free(&g);

    /* Promotion with check. */
    CHECK(game_init(&g, "6k1/4Pppp/8/8/8/8/8/4K3 w - - 0 1"));
    play_all(&g, "e7e8q");
    CHECK_STR(g.history[0].san, "e8=Q#");
    CHECK(g.outcome == OUTCOME_CHECKMATE && g.winner == SIDE_WHITE);
    game_free(&g);
}

static void test_outcomes(void) {
    Game g;

    CHECK(game_init(&g, NULL));
    play_all(&g, "f2f3 e7e5 g2g4 d8h4");
    CHECK(g.outcome == OUTCOME_CHECKMATE && g.winner == SIDE_BLACK);
    CHECK_STR(g.history[3].san, "Qh4#");
    CHECK(!game_play(&g, make_move(8, 16, MOVE_QUIET, PIECE_TYPE_NONE))); /* a2a3: game is over */
    CHECK(game_undo(&g));
    CHECK(g.outcome == OUTCOME_ONGOING);
    game_free(&g);

    CHECK(game_init(&g, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"));
    CHECK(g.outcome == OUTCOME_STALEMATE);
    game_free(&g);

    CHECK(game_init(&g, "8/8/4k3/8/8/3K4/8/8 w - - 0 1"));
    CHECK(g.outcome == OUTCOME_INSUFFICIENT_MATERIAL);
    game_free(&g);
    CHECK(game_init(&g, "8/8/4k3/8/8/3K1B2/8/8 w - - 0 1"));
    CHECK(g.outcome == OUTCOME_INSUFFICIENT_MATERIAL);
    game_free(&g);
    CHECK(game_init(&g, "8/8/4k3/8/8/3K1R2/8/8 w - - 0 1"));
    CHECK(g.outcome == OUTCOME_ONGOING);
    game_free(&g);

    CHECK(game_init(&g, "8/8/4k3/8/8/3K1R2/8/8 w - - 100 80"));
    CHECK(g.outcome == OUTCOME_FIFTY_MOVES);
    game_free(&g);

    CHECK(game_init(&g, NULL));
    play_all(&g, "g1f3 g8f6 f3g1 f6g8 g1f3 g8f6 f3g1");
    CHECK(g.outcome == OUTCOME_ONGOING);
    play_all(&g, "f6g8");
    CHECK(g.outcome == OUTCOME_THREEFOLD_REPETITION);
    CHECK(game_undo(&g) && g.outcome == OUTCOME_ONGOING);
    game_free(&g);
}

static void test_en_passant_and_castling_rights(void) {
    Game g;
    CHECK(game_init(&g, NULL));
    play_all(&g, "e2e4 a7a6 e4e5 d7d5");
    CHECK(game_position(&g)->ep_square == make_square(3, 5));
    play_all(&g, "e5d6");
    CHECK(game_position(&g)->board[make_square(3, 4)] == PIECE_NONE); /* d5 pawn removed */
    CHECK(g.history[4].captured == make_piece(SIDE_BLACK, PAWN));
    CHECK_STR(g.history[4].san, "exd6");
    game_free(&g);

    /* Moving a rook, or capturing one, removes the matching castling right. */
    CHECK(game_init(&g, "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"));
    play_all(&g, "a1a8");
    CHECK(!(game_position(&g)->castling & CASTLE_WHITE_QUEEN));
    CHECK(!(game_position(&g)->castling & CASTLE_BLACK_QUEEN));
    CHECK(game_position(&g)->castling & CASTLE_WHITE_KING);
    game_free(&g);

    /* Cannot castle out of, or through, check. */
    Position pos;
    MoveList list;
    CHECK(position_from_fen(&pos, "4k3/8/8/8/8/5r2/8/R3K2R w KQ - 0 1"));
    generate_legal_moves_from(&pos, 4, &list);
    for (int i = 0; i < list.count; ++i)
        CHECK(!(list.moves[i].flags & MOVE_CASTLE_KING));
}

int main(void) {
    test_fen();
    test_san();
    test_outcomes();
    test_en_passant_and_castling_rights();
    if (!g_failures) puts("ok  rules");
    return TEST_RESULT();
}
