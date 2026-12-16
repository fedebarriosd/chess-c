/* All drawing. Widgets are immediate-mode: they draw and report clicks in one call. */
#include <math.h>
#include <stdio.h>

#include "app.h"
#include "movegen.h"
#include "theme.h"

/* ---------------------------------------------------------- Primitives */

static Color with_alpha(Color c, float alpha) {
    c.a = (unsigned char)((float)c.a * alpha);
    return c;
}

static void fill_rounded(Rectangle r, float radius_px, Color c) {
    const float shortest = r.width < r.height ? r.width : r.height;
    DrawRectangleRounded(r, radius_px * 2.0f / shortest, 8, c);
}

static void draw_piece(const App *app, Piece piece, Rectangle dst) {
    const Texture2D tex = app->assets.pieces[piece];
    DrawTexturePro(tex, (Rectangle){0, 0, (float)tex.width, (float)tex.height}, dst, (Vector2){0, 0}, 0.0f,
                   WHITE);
}

static float ease_out_cubic(float t) {
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}

/* A left press that no one else has used yet this frame. */
static bool press_available(const App *app) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !app->click_consumed;
}

typedef enum { BUTTON_SECONDARY, BUTTON_PRIMARY } ButtonStyle;

/* Returns true on the frame the button is pressed. */
static bool button(App *app, Rectangle r, const char *label, ButtonStyle style, bool enabled) {
    const bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    Color fill = !enabled                  ? COL_BUTTON_DISABLED
                 : style == BUTTON_PRIMARY ? (hover ? COL_ACCENT_HOVER : COL_ACCENT)
                                           : (hover ? COL_BUTTON_HOVER : COL_BUTTON);
    fill_rounded(r, 8.0f, fill);
    draw_text_centered(&app->assets, FONT_BODY_BOLD, label, r,
                       !enabled                  ? COL_TEXT_MUTED
                       : style == BUTTON_PRIMARY ? (Color){20, 28, 12, 255}
                                                 : COL_TEXT);
    if (hover) app->want_cursor_hand = true;
    return hover && press_available(app);
}

/* -------------------------------------------------------------- Board */

static Rectangle inset(Rectangle r, float amount) {
    return (Rectangle){r.x + amount, r.y + amount, r.width - 2 * amount, r.height - 2 * amount};
}

static void draw_check_glow(Rectangle sq) {
    BeginScissorMode((int)sq.x, (int)sq.y, (int)sq.width, (int)sq.height);
    const Vector2 center = {sq.x + sq.width * 0.5f, sq.y + sq.height * 0.5f};
    const int steps = 14;
    for (int i = 0; i < steps; ++i) {
        const float t = (float)i / (float)(steps - 1); /* 0 = outermost */
        const float radius = sq.width * (0.78f - 0.62f * t);
        DrawCircleV(center, radius, with_alpha(COL_CHECK_GLOW, 0.075f + 0.02f * t));
    }
    EndScissorMode();
}

static void draw_coordinates(const App *app) {
    const Layout *l = &app->layout;
    const float pad = fmaxf(3.0f, l->square * 0.05f);

    for (int i = 0; i < 8; ++i) {
        const int file = app->flipped ? 7 - i : i;
        const int rank = app->flipped ? i : 7 - i;

        /* Rank numbers down the left edge, file letters along the bottom edge. */
        const Rectangle left = square_rect(l, make_square(app->flipped ? 7 : 0, rank), app->flipped);
        const bool left_light = ((app->flipped ? 7 : 0) + rank) % 2 == 1;
        const char number[2] = {(char)('1' + rank), 0};
        draw_text(&app->assets, FONT_LABEL, number, left.x + pad, left.y + pad * 0.6f,
                  left_light ? COL_SQUARE_DARK : COL_SQUARE_LIGHT);

        const int bottom_rank = app->flipped ? 7 : 0;
        const Rectangle bottom = square_rect(l, make_square(file, bottom_rank), app->flipped);
        const bool bottom_light = (file + bottom_rank) % 2 == 1;
        const char letter[2] = {(char)('a' + file), 0};
        draw_text(&app->assets, FONT_LABEL, letter,
                  bottom.x + bottom.width - pad - text_width(&app->assets, FONT_LABEL, letter),
                  bottom.y + bottom.height - pad - font_size(FONT_LABEL) * 1.15f,
                  bottom_light ? COL_SQUARE_DARK : COL_SQUARE_LIGHT);
    }
}

static bool is_animation_target(const App *app, Square sq) {
    return (app->anim[0].active && app->anim[0].to == sq) || (app->anim[1].active && app->anim[1].to == sq);
}

static void draw_board(App *app) {
    const Layout *l = &app->layout;
    const Position *pos = game_position(&app->game);
    const bool over = game_is_over(&app->game);

    /* Squares */
    for (Square sq = 0; sq < 64; ++sq) {
        const bool dark = (square_file(sq) + square_rank(sq)) % 2 == 0;
        DrawRectangleRec(square_rect(l, sq, app->flipped), dark ? COL_SQUARE_DARK : COL_SQUARE_LIGHT);
    }

    /* Last move */
    if (app->game.ply > 0) {
        const Move last = app->game.history[app->game.ply - 1].move;
        DrawRectangleRec(square_rect(l, last.from, app->flipped), COL_LAST_MOVE);
        DrawRectangleRec(square_rect(l, last.to, app->flipped), COL_LAST_MOVE);
    }

    /* King in check */
    if (!over && position_in_check(pos))
        draw_check_glow(square_rect(l, position_king_square(pos, pos->side_to_move), app->flipped));

    /* Selection and drop target */
    if (app->selected != SQUARE_NONE) {
        DrawRectangleRec(square_rect(l, app->selected, app->flipped), COL_SELECTED);
        if (app->dragging && app->hover != SQUARE_NONE && app_is_target(app, app->hover))
            DrawRectangleRec(square_rect(l, app->hover, app->flipped), COL_DROP_TARGET);
    }

    /* Legal move hints: dots on empty squares, rings around capturable pieces */
    for (int i = 0; i < app->selected_moves.count && app->selected != SQUARE_NONE; ++i) {
        const Move m = app->selected_moves.moves[i];
        if (m.promotion != PIECE_TYPE_NONE && m.promotion != QUEEN) continue; /* one hint per square */
        const Rectangle r = square_rect(l, m.to, app->flipped);
        const Vector2 c = {r.x + r.width * 0.5f, r.y + r.height * 0.5f};
        if (m.flags & MOVE_CAPTURE)
            DrawRing(c, r.width * 0.40f, r.width * 0.50f, 0.0f, 360.0f, 48, COL_MOVE_HINT);
        else
            DrawCircleV(c, r.width * 0.16f, COL_MOVE_HINT);
    }

    draw_coordinates(app);

    /* Pieces at rest */
    for (Square sq = 0; sq < 64; ++sq) {
        const Piece piece = position_piece_at(pos, sq);
        if (piece == PIECE_NONE || is_animation_target(app, sq)) continue;
        if (app->dragging && sq == app->press_square) continue;
        draw_piece(app, piece, square_rect(l, sq, app->flipped));
    }

    /* Pieces in flight */
    for (int i = 0; i < 2; ++i) {
        const AnimPiece *a = &app->anim[i];
        if (!a->active) continue;
        const Rectangle from = square_rect(l, a->from, app->flipped),
                        to = square_rect(l, a->to, app->flipped);
        const float t = ease_out_cubic(app->anim_progress);
        draw_piece(
            app, a->piece,
            (Rectangle){from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t, from.width, from.height});
    }

    /* Dragged piece follows the cursor, slightly enlarged */
    if (app->dragging && app->press_square != SQUARE_NONE) {
        const Vector2 m = GetMousePosition();
        const float size = l->square * 1.12f;
        draw_piece(app, position_piece_at(pos, app->press_square),
                   (Rectangle){m.x - size * 0.5f, m.y - size * 0.5f, size, size});
    }
}

/* -------------------------------------------------------------- Panel */

static const char *outcome_reason(Outcome o) {
    switch (o) {
    case OUTCOME_CHECKMATE: return "by checkmate";
    case OUTCOME_STALEMATE: return "by stalemate";
    case OUTCOME_INSUFFICIENT_MATERIAL: return "insufficient material";
    case OUTCOME_FIFTY_MOVES: return "fifty-move rule";
    case OUTCOME_THREEFOLD_REPETITION: return "threefold repetition";
    default: return "";
    }
}

static void divider(Rectangle panel, float y, float pad) {
    DrawRectangleRec((Rectangle){panel.x + pad, y, panel.width - 2 * pad, 1}, COL_DIVIDER);
}

static void draw_status(const App *app, float x, float y) {
    const Assets *a = &app->assets;
    const Position *pos = game_position(&app->game);
    char line1[48], line2[64];
    Color line2_color = COL_TEXT_MUTED;

    if (game_is_over(&app->game)) {
        if (app->game.outcome == OUTCOME_CHECKMATE) {
            snprintf(line1, sizeof line1, "%s wins", app->game.winner == SIDE_WHITE ? "White" : "Black");
            snprintf(line2, sizeof line2, "Checkmate");
        } else {
            snprintf(line1, sizeof line1, "Draw");
            snprintf(line2, sizeof line2, "%s", outcome_reason(app->game.outcome));
        }
    } else {
        snprintf(line1, sizeof line1, "%s to move", pos->side_to_move == SIDE_WHITE ? "White" : "Black");
        if (position_in_check(pos)) {
            snprintf(line2, sizeof line2, "Check");
            line2_color = COL_DANGER;
        } else {
            snprintf(line2, sizeof line2, "Move %u", pos->fullmove);
        }
    }

    const Side shown = game_is_over(&app->game) && app->game.outcome == OUTCOME_CHECKMATE ? app->game.winner
                                                                                          : pos->side_to_move;
    const Vector2 dot = {x + 9.0f, y + 15.0f};
    DrawCircleV(dot, 9.0f, shown == SIDE_WHITE ? (Color){244, 244, 244, 255} : (Color){18, 18, 20, 255});
    DrawRing(dot, 8.0f, 9.5f, 0, 360, 32, (Color){110, 112, 120, 255});
    draw_text(a, FONT_HEADING, line1, x + 28.0f, y - 1.0f, COL_TEXT);
    draw_text(a, FONT_BODY, line2, x + 28.0f, y + 26.0f, line2_color);
}

/* Material each side has lost since the game began, as icons grouped by type. */
static void draw_captured(const App *app, float x, float y, float width) {
    static const int value[5] = {1, 3, 3, 5, 9};
    static const PieceType order[5] = {QUEEN, ROOK, BISHOP, KNIGHT, PAWN};
    const Position *pos = game_position(&app->game);
    const Position *start = &app->game.positions[0];

    int material[2] = {0, 0};
    for (int s = 0; s < 2; ++s)
        for (int t = 0; t < 5; ++t)
            material[s] += value[t] * bb_popcount(pos->pieces[s][t]);

    for (int taker = 0; taker < 2; ++taker) {
        const Side victim = opposite((Side)taker);
        const float row_y = y + (float)taker * 30.0f;
        const float icon = 22.0f;

        /* A small disc names the side that did the capturing. */
        const Vector2 dot = {x + 6.0f, row_y + 11.0f};
        DrawCircleV(dot, 6.0f, taker == SIDE_WHITE ? (Color){244, 244, 244, 255} : (Color){18, 18, 20, 255});
        DrawRing(dot, 5.5f, 6.5f, 0, 360, 24, (Color){110, 112, 120, 255});

        float cx = x + 22.0f;
        bool any = false;
        for (int i = 0; i < 5; ++i) {
            const PieceType type = order[i];
            int missing = bb_popcount(start->pieces[victim][type]) - bb_popcount(pos->pieces[victim][type]);
            if (missing < 0) missing = 0;
            for (int n = 0; n < missing; ++n) {
                if (cx + icon > x + width - 30.0f) break;
                draw_piece(app, make_piece(victim, type), (Rectangle){cx, row_y, icon, icon});
                cx += (type == PAWN ? 9.0f : 14.0f);
                any = true;
            }
            if (missing) cx += 6.0f;
        }
        if (!any) draw_text(&app->assets, FONT_BODY, "\xE2\x80\x94", cx, row_y + 2.0f, COL_TEXT_MUTED);

        const int lead = material[taker] - material[1 - taker];
        if (lead > 0) {
            char text[16];
            snprintf(text, sizeof text, "+%d", lead);
            draw_text(&app->assets, FONT_BODY_BOLD, text,
                      x + width - text_width(&app->assets, FONT_BODY_BOLD, text), row_y + 2.0f, COL_TEXT);
        }
    }
}

static void draw_move_list(App *app, Rectangle area) {
    const Assets *a = &app->assets;
    const Game *g = &app->game;
    const float row_h = 28.0f;
    const int offset = g->positions[0].side_to_move == SIDE_BLACK ? 1 : 0;
    const int rows = (g->ply + offset + 1) / 2;
    const float content = (float)rows * row_h;
    const float max_scroll = fmaxf(0.0f, content - area.height);

    /* Stay pinned to the newest move until the user scrolls up; scrolling back down re-pins. */
    if (app->list_seen_ply != g->ply) {
        app->list_seen_ply = g->ply;
        app->list_follow = true;
    }
    if (CheckCollisionPointRec(GetMousePosition(), area)) {
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            app->list_scroll -= wheel * row_h * 2.0f;
            app->list_follow = app->list_scroll >= max_scroll - 1.0f;
        }
    }
    if (app->list_follow) app->list_scroll = max_scroll;
    if (app->list_scroll < 0.0f) app->list_scroll = 0.0f;
    if (app->list_scroll > max_scroll) app->list_scroll = max_scroll;

    if (rows == 0) {
        draw_text(a, FONT_BODY, "No moves yet", area.x, area.y + 4.0f, COL_TEXT_MUTED);
        return;
    }

    const float number_w = 40.0f, col_w = (area.width - number_w - (max_scroll > 0 ? 10.0f : 0.0f)) / 2.0f;
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    for (int row = 0; row < rows; ++row) {
        const float y = area.y + (float)row * row_h - app->list_scroll;
        if (y + row_h < area.y || y > area.y + area.height) continue;

        if (row % 2 == 0)
            fill_rounded((Rectangle){area.x, y, area.width - (max_scroll > 0 ? 10.0f : 0.0f), row_h}, 6.0f,
                         (Color){255, 255, 255, 8});

        char number[16];
        snprintf(number, sizeof number, "%u.", g->positions[0].fullmove + (unsigned)row);
        draw_text(a, FONT_BODY, number, area.x + 8.0f, y + 5.0f, COL_TEXT_MUTED);

        for (int col = 0; col < 2; ++col) {
            const int index = row * 2 + col - offset;
            if (index < 0 || index >= g->ply) continue;
            const float cx = area.x + number_w + (float)col * col_w;
            if (index == g->ply - 1)
                fill_rounded((Rectangle){cx - 6.0f, y + 2.0f, col_w - 4.0f, row_h - 4.0f}, 6.0f,
                             with_alpha(COL_ACCENT, 0.35f));
            draw_text(a, FONT_BODY_BOLD, g->history[index].san, cx, y + 5.0f, COL_TEXT);
        }
    }
    EndScissorMode();

    if (max_scroll > 0.0f) { /* slim scrollbar */
        const float track_h = area.height, thumb_h = fmaxf(24.0f, track_h * area.height / content);
        const float thumb_y = area.y + (track_h - thumb_h) * (app->list_scroll / max_scroll);
        fill_rounded((Rectangle){area.x + area.width - 5.0f, thumb_y, 4.0f, thumb_h}, 2.0f,
                     (Color){255, 255, 255, 50});
    }
}

static void draw_panel(App *app) {
    const Rectangle panel = app->layout.panel;
    const Assets *a = &app->assets;
    const float pad = 20.0f;
    const float x = panel.x + pad, width = panel.width - 2 * pad;
    float y = panel.y + pad;

    fill_rounded(panel, 12.0f, COL_PANEL);

    draw_text(a, FONT_HEADING, "Chess", x, y - 2.0f, COL_TEXT);
    draw_text(a, FONT_LABEL, "LOCAL GAME", x + width - text_width(a, FONT_LABEL, "LOCAL GAME"), y + 6.0f,
              COL_TEXT_MUTED);
    y += 38.0f;
    divider(panel, y, pad);
    y += 18.0f;

    draw_status(app, x, y);
    y += 62.0f;
    divider(panel, y, pad);
    y += 16.0f;

    draw_captured(app, x, y, width);
    y += 64.0f;
    divider(panel, y, pad);
    y += 14.0f;

    draw_text(a, FONT_LABEL, "MOVES", x, y, COL_TEXT_MUTED);
    y += 22.0f;

    const float footer_h = 18.0f, buttons_h = 40.0f;
    const float buttons_y = panel.y + panel.height - pad - footer_h - 10.0f - buttons_h;
    draw_move_list(app, (Rectangle){x - 4.0f, y, width + 8.0f, buttons_y - 14.0f - y});

    const float gap = 8.0f, bw = (width - 2 * gap) / 3.0f;
    const bool armed = GetTime() < app->new_game_armed_until;
    if (button(app, (Rectangle){x, buttons_y, bw, buttons_h}, armed ? "Confirm?" : "New game",
               armed ? BUTTON_PRIMARY : BUTTON_SECONDARY, true))
        app_request_new_game(app);
    if (button(app, (Rectangle){x + bw + gap, buttons_y, bw, buttons_h}, "Undo", BUTTON_SECONDARY,
               app->game.ply > 0))
        app_undo(app);
    if (button(app, (Rectangle){x + 2 * (bw + gap), buttons_y, bw, buttons_h}, "Flip", BUTTON_SECONDARY,
               true))
        app->flipped = !app->flipped;

    draw_text_centered(a, FONT_LABEL, "N new  \xC2\xB7  U undo  \xC2\xB7  F flip  \xC2\xB7  Ctrl+V paste FEN",
                       (Rectangle){panel.x, panel.y + panel.height - pad - footer_h, panel.width, footer_h},
                       COL_TEXT_MUTED);
}

/* -------------------------------------------------------------- Modals */

static void draw_promotion(App *app) {
    const Layout *l = &app->layout;
    const Position *pos = game_position(&app->game);
    const Side side = pos->side_to_move;
    static const PieceType choices[4] = {QUEEN, ROOK, BISHOP, KNIGHT};

    DrawRectangleRec(l->board, COL_SCRIM);

    const float cell = l->square * 1.1f, pad = l->square * 0.14f, title_h = 30.0f;
    const float card_w = cell * 4 + pad * 5, card_h = cell + pad * 2 + title_h;
    const Rectangle card = {l->board.x + (l->board.width - card_w) * 0.5f,
                            l->board.y + (l->board.height - card_h) * 0.5f, card_w, card_h};

    if (press_available(app) && !CheckCollisionPointRec(GetMousePosition(), card)) {
        app_cancel_promotion(app);
        return;
    }

    fill_rounded(card, 12.0f, COL_CARD);
    draw_text(&app->assets, FONT_BODY_BOLD, "Promote to", card.x + pad, card.y + pad * 0.8f, COL_TEXT);

    for (int i = 0; i < 4; ++i) {
        const Rectangle cellr = {card.x + pad + (float)i * (cell + pad), card.y + pad + title_h, cell, cell};
        const bool hover = CheckCollisionPointRec(GetMousePosition(), cellr);
        fill_rounded(cellr, 10.0f, hover ? COL_BUTTON_HOVER : COL_BUTTON);
        draw_piece(app, make_piece(side, choices[i]), inset(cellr, cell * 0.04f));
        if (hover) {
            app->want_cursor_hand = true;
            if (press_available(app)) {
                app_choose_promotion(app, choices[i]);
                return;
            }
        }
    }
}

static void draw_game_over(App *app) {
    const Layout *l = &app->layout;
    const Assets *a = &app->assets;
    const Game *g = &app->game;

    DrawRectangleRec(l->board, COL_SCRIM);

    const float w = fminf(l->board.width * 0.78f, 420.0f), h = 196.0f;
    const Rectangle card = {l->board.x + (l->board.width - w) * 0.5f,
                            l->board.y + (l->board.height - h) * 0.5f, w, h};

    if (press_available(app) && !CheckCollisionPointRec(GetMousePosition(), card)) {
        app->banner_dismissed = true;
        return;
    }

    fill_rounded(card, 14.0f, COL_CARD);

    char title[32];
    if (g->outcome == OUTCOME_CHECKMATE)
        snprintf(title, sizeof title, "%s wins", g->winner == SIDE_WHITE ? "White" : "Black");
    else
        snprintf(title, sizeof title, "Draw");

    draw_text_centered(a, FONT_DISPLAY, title, (Rectangle){card.x, card.y + 22.0f, card.width, 44.0f},
                       COL_TEXT);
    draw_text_centered(a, FONT_BODY, outcome_reason(g->outcome),
                       (Rectangle){card.x, card.y + 68.0f, card.width, 24.0f}, COL_TEXT_MUTED);

    const float bw = (card.width - 24.0f * 2 - 12.0f) / 2.0f, by = card.y + card.height - 24.0f - 42.0f;
    if (button(app, (Rectangle){card.x + 24.0f, by, bw, 42.0f}, "New game", BUTTON_PRIMARY, true))
        app_new_game(app, NULL);
    else if (button(app, (Rectangle){card.x + 24.0f + bw + 12.0f, by, bw, 42.0f}, "Review", BUTTON_SECONDARY,
                    true))
        app->banner_dismissed = true;
}

static void draw_debug(const App *app) {
    char fen[FEN_MAX], line[256];
    position_to_fen(game_position(&app->game), fen, sizeof fen);
    snprintf(line, sizeof line, "%d fps   hover %c%c   %s", GetFPS(),
             app->hover == SQUARE_NONE ? '-' : 'a' + square_file(app->hover),
             app->hover == SQUARE_NONE ? '-' : '1' + square_rank(app->hover), fen);

    const float w = text_width(&app->assets, FONT_BODY, line) + 20.0f;
    fill_rounded((Rectangle){8, 8, w, 30}, 8.0f, (Color){0, 0, 0, 190});
    draw_text(&app->assets, FONT_BODY, line, 18.0f, 14.0f, (Color){190, 255, 190, 255});
}

void view_draw(App *app) {
    draw_board(app);
    draw_panel(app);

    if (app->promotion_open)
        draw_promotion(app);
    else if (game_is_over(&app->game) && !app->banner_dismissed)
        draw_game_over(app);

    if (app->show_debug) draw_debug(app);
}
