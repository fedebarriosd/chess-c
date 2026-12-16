#ifndef CHESS_THEME_H
#define CHESS_THEME_H

#include <raylib.h>

/* Palette and metrics shared by every view. */

/* Board */
#define COL_SQUARE_LIGHT ((Color){240, 217, 181, 255})
#define COL_SQUARE_DARK  ((Color){181, 136, 99, 255})
#define COL_LAST_MOVE    ((Color){155, 199, 0, 105})
#define COL_SELECTED     ((Color){20, 85, 30, 110})
#define COL_DROP_TARGET  ((Color){20, 85, 30, 80})
#define COL_MOVE_HINT    ((Color){20, 85, 30, 120})
#define COL_CHECK_GLOW   ((Color){235, 30, 30, 255})

/* Window and panel */
#define COL_WINDOW          ((Color){30, 31, 34, 255})
#define COL_PANEL           ((Color){38, 39, 43, 255})
#define COL_DIVIDER         ((Color){56, 57, 62, 255})
#define COL_TEXT            ((Color){232, 233, 236, 255})
#define COL_TEXT_MUTED      ((Color){150, 153, 162, 255})
#define COL_ACCENT          ((Color){127, 166, 80, 255})
#define COL_ACCENT_HOVER    ((Color){146, 188, 97, 255})
#define COL_DANGER          ((Color){232, 98, 92, 255})
#define COL_BUTTON          ((Color){58, 59, 65, 255})
#define COL_BUTTON_HOVER    ((Color){72, 73, 80, 255})
#define COL_BUTTON_DISABLED ((Color){46, 47, 51, 255})
#define COL_SCRIM           ((Color){12, 12, 14, 150})
#define COL_CARD            ((Color){44, 45, 50, 250})

#define PANEL_WIDTH       320
#define LAYOUT_MARGIN     24
#define LAYOUT_GAP        24
#define MIN_WINDOW_WIDTH  820
#define MIN_WINDOW_HEIGHT 600
#define CORNER_RADIUS     0.12f

#endif /* CHESS_THEME_H */
