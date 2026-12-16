#include <stdio.h>
#include <string.h>

#include "app.h"

static void print_usage(const char *program) {
    printf("Usage: %s [--fen \"<FEN>\"]\n\n"
           "  --fen <FEN>   start from the given position instead of the standard one\n"
           "  -h, --help    show this message\n",
           program);
}

int main(int argc, char **argv) {
    const char *fen = NULL;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--fen") == 0 && i + 1 < argc) {
            fen = argv[++i];
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            print_usage(argv[0]);
            return 2;
        }
    }

    App app;
    if (!app_init(&app, fen)) return 1;

    while (!app_should_quit(&app))
        app_frame(&app);

    app_shutdown(&app);
    return 0;
}
