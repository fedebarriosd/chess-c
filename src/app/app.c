#include "app.h"

#include <math.h>
#include <string.h>

#include "movegen.h"
#include "theme.h"

#define ANIMATION_SECONDS        0.16f
#define DRAG_THRESHOLD_PX        5.0f
#define NEW_GAME_CONFIRM_SECONDS 3.0

/* ------------------------------------------------------------- Geometry */

Layout layout_compute(int width, int height) {
    Layout l;
    float side = (float)(height - 2 * LAYOUT_MARGIN);
    const float by_width = (float)(width - PANEL_WIDTH - LAYOUT_GAP - 2 * LAYOUT_MARGIN);
    if (by_width < side) side = by_width;
    side = floorf(side / 8.0f) * 8.0f; /* whole-pixel squares keep edges crisp */
    if (side < 8.0f * 32.0f) side = 8.0f * 32.0f;

    const float total = side + LAYOUT_GAP + PANEL_WIDTH;
    const float x = floorf(((float)width - total) * 0.5f);
    const float y = floorf(((float)height - side) * 0.5f);

    l.square = side / 8.0f;
    l.board = (Rectangle){x, y, side, side};
    l.panel = (Rectangle){x + side + LAYOUT_GAP, y, PANEL_WIDTH, side};
    return l;
}

Rectangle square_rect(const Layout *l, Square sq, bool flipped) {
    const int file = square_file(sq), rank = square_rank(sq);
    const int col = flipped ? 7 - file : file;
    const int row = flipped ? rank : 7 - rank;
    return (Rectangle){l->board.x + (float)col * l->square, l->board.y + (float)row * l->square, l->square,
                       l->square};
}

Square square_at(const Layout *l, Vector2 p, bool flipped) {
    if (!CheckCollisionPointRec(p, l->board)) return SQUARE_NONE;
    const int col = (int)((p.x - l->board.x) / l->square);
    const int row = (int)((p.y - l->board.y) / l->square);
    if (col < 0 || col > 7 || row < 0 || row > 7) return SQUARE_NONE;
    return make_square(flipped ? 7 - col : col, flipped ? row : 7 - row);
}

/* ----------------------------------------------------------- Selection */

static void clear_selection(App *app) {
    app->selected = SQUARE_NONE;
    app->selected_moves.count = 0;
    app->press_square = SQUARE_NONE;
    app->dragging = false;
}

static void select_square(App *app, Square sq) {
    app->selected = sq;
    generate_legal_moves_from(game_position(&app->game), sq, &app->selected_moves);
}

bool app_is_selectable(const App *app, Square sq) {
    if (game_is_over(&app->game) || app->promotion_open) return false;
    const Position *pos = game_position(&app->game);
    const Piece piece = position_piece_at(pos, sq);
    return piece != PIECE_NONE && piece_side(piece) == pos->side_to_move;
}

bool app_is_target(const App *app, Square sq) {
    for (int i = 0; i < app->selected_moves.count; ++i)
        if (app->selected_moves.moves[i].to == sq) return true;
    return false;
}

/* ------------------------------------------------------------- Moves */

static void start_animation(App *app, const Position *before, Move m) {
    const Piece piece = position_piece_at(before, m.from);
    app->anim[0] = (AnimPiece){true, piece, m.from, m.to};
    app->anim[1].active = false;

    if (m.flags & (MOVE_CASTLE_KING | MOVE_CASTLE_QUEEN)) {
        const bool kingside = (m.flags & MOVE_CASTLE_KING) != 0;
        const Square rook_from = kingside ? m.to + 1 : m.to - 2;
        const Square rook_to = kingside ? m.to - 1 : m.to + 1;
        app->anim[1] = (AnimPiece){true, position_piece_at(before, rook_from), rook_from, rook_to};
    }
    app->anim_progress = 0.0f;
}

static void play_move_sound(const App *app, Move m) {
    const Assets *a = &app->assets;
    const Position *pos = game_position(&app->game);

    if (app->game.outcome == OUTCOME_CHECKMATE || position_in_check(pos))
        play_sound(a, a->check);
    else if (m.flags & (MOVE_CASTLE_KING | MOVE_CASTLE_QUEEN))
        play_sound(a, a->castle);
    else if (m.promotion != PIECE_TYPE_NONE)
        play_sound(a, a->promotion);
    else if (m.flags & MOVE_CAPTURE)
        play_sound(a, a->capture);
    else
        play_sound(a, a->move);
}

static void play_move(App *app, Move m, bool animate) {
    const Position before = *game_position(&app->game);
    if (!game_play(&app->game, m)) return;

    clear_selection(app);
    app->banner_dismissed = false;
    if (animate)
        start_animation(app, &before, m);
    else
        app->anim[0].active = app->anim[1].active = false;
    play_move_sound(app, m);
}

/* Plays from -> to, opening the promotion picker first when needed. */
static bool try_move(App *app, Square from, Square to, bool animate) {
    Move candidate = {0};
    bool found = false, promotion = false;
    for (int i = 0; i < app->selected_moves.count; ++i) {
        const Move m = app->selected_moves.moves[i];
        if (m.from != from || m.to != to) continue;
        candidate = m;
        found = true;
        if (m.promotion != PIECE_TYPE_NONE) promotion = true;
    }
    if (!found) return false;

    if (promotion) {
        app->promotion_open = true;
        app->promotion_from = from;
        app->promotion_to = to;
        app->dragging = false;
        return true;
    }
    play_move(app, candidate, animate);
    return true;
}

void app_choose_promotion(App *app, PieceType type) {
    if (!app->promotion_open) return;
    Move m = make_move(app->promotion_from, app->promotion_to, MOVE_QUIET, type);
    /* Recover the capture flag from the generated list. */
    for (int i = 0; i < app->selected_moves.count; ++i) {
        const Move c = app->selected_moves.moves[i];
        if (c.from == m.from && c.to == m.to && c.promotion == type) m = c;
    }
    app->promotion_open = false;
    play_move(app, m, false);
}

void app_cancel_promotion(App *app) {
    app->promotion_open = false;
    app->dragging = false;
}

void app_new_game(App *app, const char *fen) {
    if (!game_reset(&app->game, fen)) {
        TraceLog(LOG_WARNING, "GAME: invalid FEN, keeping the current game");
        return;
    }
    clear_selection(app);
    app->promotion_open = false;
    app->anim[0].active = app->anim[1].active = false;
    app->banner_dismissed = false;
    app->new_game_armed_until = 0.0;
    app->list_seen_ply = -1;
}

/* A game in progress asks for a second press so a stray key cannot wipe it. */
void app_request_new_game(App *app) {
    const bool in_progress = app->game.ply > 0 && !game_is_over(&app->game);
    if (in_progress && GetTime() > app->new_game_armed_until) {
        app->new_game_armed_until = GetTime() + NEW_GAME_CONFIRM_SECONDS;
        return;
    }
    app_new_game(app, NULL);
}

void app_undo(App *app) {
    if (!game_undo(&app->game)) return;
    clear_selection(app);
    app->promotion_open = false;
    app->anim[0].active = app->anim[1].active = false;
    app->banner_dismissed = false;
}

/* --------------------------------------------------------------- Input */

static void handle_board_mouse(App *app) {
    const Vector2 mouse = GetMousePosition();
    app->hover = square_at(&app->layout, mouse, app->flipped);

    if (app->promotion_open || (game_is_over(&app->game) && !app->banner_dismissed)) return;

    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        clear_selection(app);
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && app->hover != SQUARE_NONE) {
        app->click_consumed = true; /* widgets drawn later this frame must not see it again */
        app->press_square = SQUARE_NONE;
        app->dragging = false;
        if (app->selected != SQUARE_NONE && app_is_target(app, app->hover)) {
            try_move(app, app->selected, app->hover, true);
        } else if (app_is_selectable(app, app->hover)) {
            app->press_was_selected = (app->selected == app->hover);
            select_square(app, app->hover);
            app->press_square = app->hover;
            app->press_position = mouse;
        } else {
            clear_selection(app);
        }
    }

    if (app->press_square != SQUARE_NONE && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !app->dragging) {
        const float dx = mouse.x - app->press_position.x, dy = mouse.y - app->press_position.y;
        if (dx * dx + dy * dy > DRAG_THRESHOLD_PX * DRAG_THRESHOLD_PX) app->dragging = true;
    }

    if (app->press_square != SQUARE_NONE && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        const Square from = app->press_square;
        if (app->dragging) {
            app->dragging = false;
            if (app->hover != SQUARE_NONE && app->hover != from && app_is_target(app, app->hover))
                try_move(app, from, app->hover, false);
        } else if (app->press_was_selected) {
            clear_selection(app);
        }
        app->press_square = SQUARE_NONE;
    }

    /* A drag that ends outside the window must not leave the piece stuck to the cursor. */
    if (app->dragging && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) app->dragging = false;
}

static void handle_keyboard(App *app) {
    if (app->promotion_open) {
        if (IsKeyPressed(KEY_Q))
            app_choose_promotion(app, QUEEN);
        else if (IsKeyPressed(KEY_R))
            app_choose_promotion(app, ROOK);
        else if (IsKeyPressed(KEY_B))
            app_choose_promotion(app, BISHOP);
        else if (IsKeyPressed(KEY_N))
            app_choose_promotion(app, KNIGHT);
        else if (IsKeyPressed(KEY_ESCAPE))
            app_cancel_promotion(app);
        return;
    }

    const bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
                      IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);

    if (IsKeyPressed(KEY_Q)) {
        app->quit_requested = true; /* (while promoting, Q picks the queen instead: handled above) */
    } else if (ctrl && IsKeyPressed(KEY_C)) {
        char fen[FEN_MAX];
        position_to_fen(game_position(&app->game), fen, sizeof fen);
        SetClipboardText(fen);
    } else if (ctrl && IsKeyPressed(KEY_V)) {
        const char *text = GetClipboardText();
        if (text) app_new_game(app, text);
    } else if (!ctrl && IsKeyPressed(KEY_N)) {
        app_request_new_game(app);
    } else if (!ctrl && (IsKeyPressed(KEY_U) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_LEFT))) {
        app_undo(app);
    } else if (!ctrl && IsKeyPressed(KEY_F)) {
        app->flipped = !app->flipped;
    } else if (IsKeyPressed(KEY_F3)) {
        app->show_debug = !app->show_debug;
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        if (game_is_over(&app->game) && !app->banner_dismissed)
            app->banner_dismissed = true;
        else
            clear_selection(app);
    }
}

static void update_animation(App *app) {
    if (!app->anim[0].active && !app->anim[1].active) return;
    app->anim_progress += GetFrameTime() / ANIMATION_SECONDS;
    if (app->anim_progress >= 1.0f) {
        app->anim_progress = 1.0f;
        app->anim[0].active = app->anim[1].active = false;
    }
}

/* ------------------------------------------------------------ Lifecycle */

bool app_init(App *app, const char *fen) {
    *app = (App){0};
    app->selected = SQUARE_NONE;
    app->press_square = SQUARE_NONE;
    app->hover = SQUARE_NONE;
    app->list_seen_ply = -1;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(PANEL_WIDTH + 720 + LAYOUT_GAP + 2 * LAYOUT_MARGIN - 40, 768, "Chess");
    SetWindowMinSize(MIN_WINDOW_WIDTH, MIN_WINDOW_HEIGHT);
    SetExitKey(KEY_NULL); /* Esc cancels the current action instead of quitting */
    SetTargetFPS(60);
    InitAudioDevice();

    if (!assets_load(&app->assets)) {
        CloseAudioDevice();
        CloseWindow();
        return false;
    }

    if (!game_init(&app->game, fen)) {
        TraceLog(LOG_ERROR, "GAME: could not start from the requested position");
        assets_unload(&app->assets);
        CloseAudioDevice();
        CloseWindow();
        return false;
    }
    app->layout = layout_compute(GetScreenWidth(), GetScreenHeight());
    return true;
}

void app_frame(App *app) {
    app->layout = layout_compute(GetScreenWidth(), GetScreenHeight());
    app->want_cursor_hand = false;
    app->click_consumed = false;

    handle_keyboard(app);
    handle_board_mouse(app);
    update_animation(app);

    if (app->hover != SQUARE_NONE && (app_is_selectable(app, app->hover) ||
                                      (app->selected != SQUARE_NONE && app_is_target(app, app->hover))))
        app->want_cursor_hand = true;

    BeginDrawing();
    ClearBackground(COL_WINDOW);
    view_draw(app);
    SetMouseCursor(app->want_cursor_hand || app->dragging ? MOUSE_CURSOR_POINTING_HAND
                                                          : MOUSE_CURSOR_DEFAULT);
    EndDrawing();
}

bool app_should_quit(const App *app) {
    return app->quit_requested || WindowShouldClose();
}

void app_shutdown(App *app) {
    game_free(&app->game);
    assets_unload(&app->assets);
    CloseAudioDevice();
    CloseWindow();
}
