#ifndef CHESS_MOVEGEN_H
#define CHESS_MOVEGEN_H

#include <stdint.h>

#include "position.h"

/* True if `sq` is attacked by any piece of side `by`. */
bool is_square_attacked(const Position *pos, Square sq, Side by);

/* True if the side to move is in check. */
bool position_in_check(const Position *pos);

/* Fills `list` with every legal move for the side to move and returns their number. */
int generate_legal_moves(const Position *pos, MoveList *list);

/* Same as above, restricted to moves of the piece on `from`. */
int generate_legal_moves_from(const Position *pos, Square from, MoveList *list);

/* Counts leaf nodes of the legal move tree to `depth` plies. */
uint64_t perft(const Position *pos, int depth);

#endif /* CHESS_MOVEGEN_H */
