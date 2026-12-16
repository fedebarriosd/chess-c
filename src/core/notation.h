#ifndef CHESS_NOTATION_H
#define CHESS_NOTATION_H

#include "position.h"

#define SAN_MAX 16
#define UCI_MAX 8

/* Long algebraic / UCI form, e.g. "e2e4" or "e7e8q". */
void move_to_uci(Move move, char out[UCI_MAX]);

/* Finds the legal move matching a UCI string. Returns false if there is none. */
bool move_from_uci(const Position *pos, const char *uci, Move *out);

/* Standard algebraic notation, e.g. "Nbd7", "exd5", "O-O", "e8=Q#". `move` must be legal in `pos`. */
void move_to_san(const Position *pos, Move move, char out[SAN_MAX]);

#endif /* CHESS_NOTATION_H */
