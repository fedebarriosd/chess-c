#ifndef CHESS_ASSETS_H
#define CHESS_ASSETS_H

#include <raylib.h>

#include "types.h"

typedef enum {
    FONT_LABEL,     /* 12 px semibold: coordinates, captions */
    FONT_BODY,      /* 15 px regular */
    FONT_BODY_BOLD, /* 15 px semibold */
    FONT_HEADING,   /* 22 px semibold */
    FONT_DISPLAY,   /* 32 px semibold */
    FONT_COUNT
} FontId;

typedef struct {
    Texture2D pieces[12]; /* indexed by Piece */
    Font fonts[FONT_COUNT];
    bool font_owned[FONT_COUNT];
    Sound move, capture, castle, promotion, check;
    bool audio;
} Assets;

/* Loads textures, fonts and sounds. Missing sounds only disable audio; missing art is fatal. */
bool assets_load(Assets *assets);
void assets_unload(Assets *assets);

float font_size(FontId id);
void draw_text(const Assets *assets, FontId id, const char *text, float x, float y, Color color);
float text_width(const Assets *assets, FontId id, const char *text);
void draw_text_centered(const Assets *assets, FontId id, const char *text, Rectangle area, Color color);

void play_sound(const Assets *assets, Sound sound);

#endif /* CHESS_ASSETS_H */
