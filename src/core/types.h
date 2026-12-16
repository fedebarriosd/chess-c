#ifndef CHESS_TYPES_H
#define CHESS_TYPES_H

#include <stdbool.h>
#include <stdint.h>

/* Squares are numbered a1 = 0, b1 = 1, ... h8 = 63 (rank * 8 + file). */
typedef int Square;
#define SQUARE_NONE (-1)

typedef enum { SIDE_WHITE = 0, SIDE_BLACK = 1 } Side;

typedef enum {
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
    PIECE_TYPE_COUNT,
    PIECE_TYPE_NONE = PIECE_TYPE_COUNT
} PieceType;

/* A coloured piece: side * 6 + type. PIECE_NONE marks an empty square. */
typedef uint8_t Piece;
#define PIECE_NONE 12

typedef enum {
    CASTLE_WHITE_KING = 1,
    CASTLE_WHITE_QUEEN = 2,
    CASTLE_BLACK_KING = 4,
    CASTLE_BLACK_QUEEN = 8
} CastlingRight;

typedef enum {
    MOVE_QUIET = 0,
    MOVE_CAPTURE = 1,
    MOVE_EN_PASSANT = 2, /* always combined with MOVE_CAPTURE */
    MOVE_DOUBLE_PUSH = 4,
    MOVE_CASTLE_KING = 8,
    MOVE_CASTLE_QUEEN = 16
} MoveFlags;

typedef struct {
    uint8_t from;
    uint8_t to;
    uint8_t promotion; /* PieceType, or PIECE_TYPE_NONE */
    uint8_t flags;     /* MoveFlags bitmask */
} Move;

#define MAX_MOVES 256

typedef struct {
    Move moves[MAX_MOVES];
    int count;
} MoveList;

static inline Square make_square(int file, int rank) {
    return rank * 8 + file;
}
static inline int square_file(Square sq) {
    return sq & 7;
}
static inline int square_rank(Square sq) {
    return sq >> 3;
}

static inline Piece make_piece(Side side, PieceType type) {
    return (Piece)(side * 6 + type);
}
static inline Side piece_side(Piece p) {
    return p >= 6 ? SIDE_BLACK : SIDE_WHITE;
}
static inline PieceType piece_type(Piece p) {
    return (PieceType)(p % 6);
}

static inline Side opposite(Side s) {
    return (Side)(s ^ 1);
}

static inline Move make_move(Square from, Square to, uint8_t flags, PieceType promotion) {
    Move m = {(uint8_t)from, (uint8_t)to, (uint8_t)promotion, flags};
    return m;
}

static inline bool move_equals(Move a, Move b) {
    return a.from == b.from && a.to == b.to && a.promotion == b.promotion;
}

#endif /* CHESS_TYPES_H */
