#ifndef CHESS_POSITION_H
#define CHESS_POSITION_H

#include <stddef.h>

#include "bitboard.h"
#include "types.h"

#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
#define FEN_MAX   96

typedef struct {
    Bitboard pieces[2][PIECE_TYPE_COUNT]; /* [side][type] */
    Bitboard occupied[2];                 /* all pieces of each side */
    Bitboard all;                         /* every piece on the board */
    Piece board[64];                      /* mailbox: piece on each square */
    Side side_to_move;
    uint8_t castling;  /* CastlingRight bitmask */
    int8_t ep_square;  /* en passant target, or SQUARE_NONE. Only set when a capture exists. */
    uint16_t halfmove; /* plies since the last capture or pawn move */
    uint16_t fullmove; /* starts at 1, incremented after Black moves */
} Position;

void position_set_startpos(Position *pos);

/* Parses a FEN string. Returns false (leaving `pos` unspecified) if it is malformed or illegal. */
bool position_from_fen(Position *pos, const char *fen);
void position_to_fen(const Position *pos, char *out, size_t size);

static inline Piece position_piece_at(const Position *pos, Square sq) {
    return pos->board[sq];
}
Square position_king_square(const Position *pos, Side side);

/* Applies a move. The move must be legal (see movegen.h); no validation is performed. */
void position_make_move(Position *pos, Move move);

/* True when both positions allow the same set of moves (used for repetition detection). */
bool position_same_state(const Position *a, const Position *b);

/* K vs K, K+minor vs K, or only same-coloured bishops: no mate can be forced. */
bool position_insufficient_material(const Position *pos);

#endif /* CHESS_POSITION_H */
