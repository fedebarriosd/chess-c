#ifndef CHESS_GAME_H
#define CHESS_GAME_H

#include "notation.h"
#include "position.h"

typedef enum {
    OUTCOME_ONGOING,
    OUTCOME_CHECKMATE,
    OUTCOME_STALEMATE,
    OUTCOME_INSUFFICIENT_MATERIAL,
    OUTCOME_FIFTY_MOVES,
    OUTCOME_THREEFOLD_REPETITION
} Outcome;

typedef struct {
    Move move;
    char san[SAN_MAX];
    Piece captured; /* PIECE_NONE when the move captured nothing */
} HistoryEntry;

/*
 * A game: the full list of positions and moves played so far, with undo and
 * automatic detection of checkmate, stalemate and the drawing rules.
 * positions[i] is the position after i plies; history[i] leads from i to i + 1.
 */
typedef struct {
    Position *positions;
    HistoryEntry *history;
    int ply; /* number of moves played */
    int capacity;
    Outcome outcome;
    Side winner; /* meaningful only when outcome == OUTCOME_CHECKMATE */
} Game;

/* `fen` may be NULL for the standard start position. Returns false on allocation failure or bad FEN. */
bool game_init(Game *game, const char *fen);
void game_free(Game *game);

static inline const Position *game_position(const Game *game) {
    return &game->positions[game->ply];
}

/* Plays a legal move. Returns false if the game is over or the move is not legal. */
bool game_play(Game *game, Move move);

/* Takes back the last move. Returns false if there is none. */
bool game_undo(Game *game);

/* Restarts from `fen` (or the start position when NULL), discarding the history. */
bool game_reset(Game *game, const char *fen);

static inline bool game_is_over(const Game *game) {
    return game->outcome != OUTCOME_ONGOING;
}

#endif /* CHESS_GAME_H */
