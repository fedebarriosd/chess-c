#include "game.h"

#include <stdlib.h>
#include <string.h>

#include "movegen.h"

static bool ensure_capacity(Game *g, int needed) {
    if (needed <= g->capacity) return true;

    int capacity = g->capacity ? g->capacity : 64;
    while (capacity < needed)
        capacity *= 2;

    Position *positions = realloc(g->positions, (size_t)(capacity + 1) * sizeof *positions);
    if (positions) g->positions = positions;
    HistoryEntry *history = realloc(g->history, (size_t)capacity * sizeof *history);
    if (history) g->history = history;
    if (!positions || !history) return false;

    g->capacity = capacity;
    return true;
}

static void update_outcome(Game *g) {
    const Position *pos = game_position(g);
    MoveList moves;

    g->outcome = OUTCOME_ONGOING;
    g->winner = SIDE_WHITE;

    if (generate_legal_moves(pos, &moves) == 0) {
        if (position_in_check(pos)) {
            g->outcome = OUTCOME_CHECKMATE;
            g->winner = opposite(pos->side_to_move);
        } else {
            g->outcome = OUTCOME_STALEMATE;
        }
        return;
    }
    if (position_insufficient_material(pos)) {
        g->outcome = OUTCOME_INSUFFICIENT_MATERIAL;
        return;
    }
    if (pos->halfmove >= 100) {
        g->outcome = OUTCOME_FIFTY_MOVES;
        return;
    }

    /* Repetition: only positions since the last irreversible move can match. */
    int repeats = 1;
    const int oldest = g->ply - (int)pos->halfmove;
    for (int i = g->ply - 2; i >= 0 && i >= oldest; i -= 2) {
        if (position_same_state(&g->positions[i], pos)) ++repeats;
    }
    if (repeats >= 3) g->outcome = OUTCOME_THREEFOLD_REPETITION;
}

bool game_reset(Game *g, const char *fen) {
    if (!ensure_capacity(g, 1)) return false;
    if (!position_from_fen(&g->positions[0], fen ? fen : START_FEN)) return false;
    g->ply = 0;
    update_outcome(g);
    return true;
}

bool game_init(Game *g, const char *fen) {
    memset(g, 0, sizeof *g);
    if (!game_reset(g, fen)) {
        game_free(g);
        return false;
    }
    return true;
}

void game_free(Game *g) {
    free(g->positions);
    free(g->history);
    memset(g, 0, sizeof *g);
}

bool game_play(Game *g, Move move) {
    if (game_is_over(g)) return false;

    const Position *current = game_position(g);
    MoveList legal;
    generate_legal_moves(current, &legal);

    const Move *match = NULL;
    for (int i = 0; i < legal.count && !match; ++i) {
        if (move_equals(legal.moves[i], move)) match = &legal.moves[i];
    }
    if (!match || !ensure_capacity(g, g->ply + 1)) return false;

    /* Re-read: ensure_capacity may have moved the buffer. */
    current = game_position(g);
    HistoryEntry *entry = &g->history[g->ply];
    entry->move = *match;
    entry->captured = (match->flags & MOVE_EN_PASSANT) ? make_piece(opposite(current->side_to_move), PAWN)
                                                       : current->board[match->to];
    move_to_san(current, *match, entry->san);

    g->positions[g->ply + 1] = *current;
    position_make_move(&g->positions[g->ply + 1], *match);
    ++g->ply;
    update_outcome(g);
    return true;
}

bool game_undo(Game *g) {
    if (g->ply == 0) return false;
    --g->ply;
    update_outcome(g);
    return true;
}
