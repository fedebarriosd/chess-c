/* Minimal assertion helpers for the test executables (no external dependencies). */
#ifndef CHESS_TEST_CHECK_H
#define CHESS_TEST_CHECK_H

#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #cond);                         \
            ++g_failures;                                                                                    \
        }                                                                                                    \
    } while (0)

#define CHECK_EQ_U64(actual, expected)                                                                       \
    do {                                                                                                     \
        unsigned long long a_ = (actual), e_ = (expected);                                                   \
        if (a_ != e_) {                                                                                      \
            fprintf(stderr, "%s:%d: %s: got %llu, expected %llu\n", __FILE__, __LINE__, #actual, a_, e_);    \
            ++g_failures;                                                                                    \
        }                                                                                                    \
    } while (0)

#define CHECK_STR(actual, expected)                                                                          \
    do {                                                                                                     \
        const char *a_ = (actual), *e_ = (expected);                                                         \
        if (strcmp(a_, e_) != 0) {                                                                           \
            fprintf(stderr, "%s:%d: got \"%s\", expected \"%s\"\n", __FILE__, __LINE__, a_, e_);             \
            ++g_failures;                                                                                    \
        }                                                                                                    \
    } while (0)

#define TEST_RESULT() (g_failures ? (fprintf(stderr, "%d check(s) failed\n", g_failures), 1) : 0)

#endif /* CHESS_TEST_CHECK_H */
