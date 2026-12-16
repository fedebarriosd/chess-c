#ifndef CHESS_APP_H
#define CHESS_APP_H

#include <raylib.h>

#include "assets.h"
#include "game.h"

typedef struct {
    Rectangle board;
    float square; /* side of one square, in pixels */
    Rectangle panel;
} Layout;

typedef struct {
    bool active;
    Piece piece;
    Square from, to;
} AnimPiece;

typedef struct {
    Game game;
    Assets assets;
    Layout layout;

    bool flipped; /* view from Black's side */

    /* Selection and drag & drop */
    Square selected;
    MoveList selected_moves;
    Square press_square; /* piece under the mouse since the button went down */
    bool press_was_selected;
    bool dragging;
    Vector2 press_position;
    Square hover;

    /* Promotion picker */
    bool promotion_open;
    Square promotion_from, promotion_to;

    /* Move animation (index 1 is the rook when castling) */
    AnimPiece anim[2];
    float anim_progress;

    /* Interface state */
    bool banner_dismissed;
    bool show_debug;
    double new_game_armed_until;
    float list_scroll;
    bool list_follow;
    int list_seen_ply;
    bool want_cursor_hand;
    bool quit_requested;
    bool click_consumed; /* the left press of this frame was already used by the board */
} App;

/* Creates the window and loads assets. `fen` may be NULL. Returns false on failure. */
bool app_init(App *app, const char *fen);
void app_frame(App *app);
/* True once the window was closed or the user asked to quit. */
bool app_should_quit(const App *app);
void app_shutdown(App *app);

/* Helpers shared between the controller (app.c) and the views (view.c). */
Layout layout_compute(int width, int height);
Rectangle square_rect(const Layout *layout, Square sq, bool flipped);
Square square_at(const Layout *layout, Vector2 point, bool flipped);

bool app_is_selectable(const App *app, Square sq);
bool app_is_target(const App *app, Square sq);
void app_new_game(App *app, const char *fen);
void app_request_new_game(App *app);
void app_undo(App *app);
void app_choose_promotion(App *app, PieceType type);
void app_cancel_promotion(App *app);

/* Drawing (view.c) */
void view_draw(App *app);

#endif /* CHESS_APP_H */
