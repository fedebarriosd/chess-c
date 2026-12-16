#include "assets.h"

#include <stdio.h>
#include <string.h>

#ifndef CHESS_INSTALL_ASSET_DIR
#define CHESS_INSTALL_ASSET_DIR ""
#endif

#define ASSET_PATH_MAX 512

static const float FONT_SIZES[FONT_COUNT] = {12.0f, 15.0f, 15.0f, 22.0f, 32.0f};
/* The smallest size needs a little air to keep words from running together. */
static const float FONT_SPACING[FONT_COUNT] = {0.6f, 0.0f, 0.0f, 0.0f, 0.0f};

float font_size(FontId id) {
    return FONT_SIZES[id];
}

static bool has_piece_art(const char *dir) {
    char probe[ASSET_PATH_MAX + 32];
    snprintf(probe, sizeof probe, "%.*s/pieces/cburnett/wK.png", ASSET_PATH_MAX - 1, dir);
    return FileExists(probe);
}

/* Looks next to the executable first, then at the install prefix, then in the working directory. */
static bool find_asset_dir(char *out, size_t size) {
    const char *app_dir = GetApplicationDirectory();
    char candidates[4][ASSET_PATH_MAX];
    snprintf(candidates[0], sizeof candidates[0], "%.*sassets", ASSET_PATH_MAX - 8, app_dir);
    snprintf(candidates[1], sizeof candidates[1], "%.*s../share/chess/assets", ASSET_PATH_MAX - 24, app_dir);
    snprintf(candidates[2], sizeof candidates[2], "%s", CHESS_INSTALL_ASSET_DIR);
    snprintf(candidates[3], sizeof candidates[3], "assets");

    for (int i = 0; i < 4; ++i) {
        const size_t length = strlen(candidates[i]);
        if (length > 0 && length < size && has_piece_art(candidates[i])) {
            memcpy(out, candidates[i], length + 1);
            return true;
        }
    }
    return false;
}

static Font load_ui_font(const char *path, int size) {
    /* Basic Latin, Latin-1 and a few typographic symbols. */
    int codepoints[96 + 96 + 5];
    int n = 0;
    for (int c = 32; c < 127; ++c)
        codepoints[n++] = c;
    for (int c = 160; c < 256; ++c)
        codepoints[n++] = c;
    codepoints[n++] = 0x2013;
    codepoints[n++] = 0x2014;
    codepoints[n++] = 0x2022;
    codepoints[n++] = 0x2026;
    codepoints[n++] = 0x00B7;

    Font font = LoadFontEx(path, size, codepoints, n);
    if (IsFontValid(font)) SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    return font;
}

static Sound load_sound(const char *dir, const char *name, bool *ok) {
    char path[ASSET_PATH_MAX + 64];
    snprintf(path, sizeof path, "%.*s/sounds/%s", ASSET_PATH_MAX - 1, dir, name);
    Sound sound = LoadSound(path);
    if (!IsSoundValid(sound)) {
        TraceLog(LOG_WARNING, "ASSETS: sound %s could not be loaded", path);
        *ok = false;
    }
    return sound;
}

bool assets_load(Assets *a) {
    *a = (Assets){0};

    char dir[ASSET_PATH_MAX];
    if (!find_asset_dir(dir, sizeof dir)) {
        TraceLog(LOG_ERROR, "ASSETS: 'assets' directory not found (looked next to the executable and in the "
                            "working directory)");
        return false;
    }
    TraceLog(LOG_INFO, "ASSETS: using %s", dir);

    static const char type_letters[] = "PNBRQK";
    for (int p = 0; p < 12; ++p) {
        char path[ASSET_PATH_MAX + 64];
        snprintf(path, sizeof path, "%.*s/pieces/cburnett/%c%c.png", ASSET_PATH_MAX - 1, dir,
                 p < 6 ? 'w' : 'b', type_letters[p % 6]);
        a->pieces[p] = LoadTexture(path);
        if (!IsTextureValid(a->pieces[p])) {
            TraceLog(LOG_ERROR, "ASSETS: cannot load %s", path);
            assets_unload(a);
            return false;
        }
        GenTextureMipmaps(&a->pieces[p]);
        SetTextureFilter(a->pieces[p], TEXTURE_FILTER_TRILINEAR);
    }

    char icon_path[ASSET_PATH_MAX + 64];
    snprintf(icon_path, sizeof icon_path, "%.*s/pieces/cburnett/wN.png", ASSET_PATH_MAX - 1, dir);
    Image icon = LoadImage(icon_path);
    if (IsImageValid(icon)) SetWindowIcon(icon);
    UnloadImage(icon);

    static const char *const font_files[FONT_COUNT] = {"Inter-SemiBold.ttf", "Inter-Regular.ttf",
                                                       "Inter-SemiBold.ttf", "Inter-SemiBold.ttf",
                                                       "Inter-SemiBold.ttf"};
    for (int i = 0; i < FONT_COUNT; ++i) {
        char path[ASSET_PATH_MAX + 64];
        snprintf(path, sizeof path, "%.*s/fonts/%s", ASSET_PATH_MAX - 1, dir, font_files[i]);
        a->fonts[i] = load_ui_font(path, (int)FONT_SIZES[i]);
        a->font_owned[i] = IsFontValid(a->fonts[i]);
        if (!a->font_owned[i]) {
            TraceLog(LOG_WARNING, "ASSETS: font %s unavailable, using raylib default", path);
            a->fonts[i] = GetFontDefault();
        }
    }

    a->audio = IsAudioDeviceReady();
    if (a->audio) {
        bool ok = true;
        a->move = load_sound(dir, "move.wav", &ok);
        a->capture = load_sound(dir, "capture.wav", &ok);
        a->castle = load_sound(dir, "castle.wav", &ok);
        a->promotion = load_sound(dir, "promo.wav", &ok);
        a->check = load_sound(dir, "check.wav", &ok);
        a->audio = ok;
    } else {
        TraceLog(LOG_WARNING, "ASSETS: no audio device, sound effects disabled");
    }
    return true;
}

void assets_unload(Assets *a) {
    for (int i = 0; i < 12; ++i)
        if (IsTextureValid(a->pieces[i])) UnloadTexture(a->pieces[i]);
    for (int i = 0; i < FONT_COUNT; ++i)
        if (a->font_owned[i]) UnloadFont(a->fonts[i]);
    if (a->audio) {
        UnloadSound(a->move);
        UnloadSound(a->capture);
        UnloadSound(a->castle);
        UnloadSound(a->promotion);
        UnloadSound(a->check);
    }
    *a = (Assets){0};
}

void draw_text(const Assets *a, FontId id, const char *text, float x, float y, Color color) {
    DrawTextEx(a->fonts[id], text, (Vector2){x, y}, FONT_SIZES[id], FONT_SPACING[id], color);
}

float text_width(const Assets *a, FontId id, const char *text) {
    return MeasureTextEx(a->fonts[id], text, FONT_SIZES[id], FONT_SPACING[id]).x;
}

void draw_text_centered(const Assets *a, FontId id, const char *text, Rectangle area, Color color) {
    const Vector2 size = MeasureTextEx(a->fonts[id], text, FONT_SIZES[id], FONT_SPACING[id]);
    draw_text(a, id, text, area.x + (area.width - size.x) * 0.5f, area.y + (area.height - size.y) * 0.5f,
              color);
}

void play_sound(const Assets *a, Sound sound) {
    if (a->audio) PlaySound(sound);
}
