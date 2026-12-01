/**
 * @file clib_test.h
 * @brief Kleines Testframework fuer clib (reines C11, keine Abhaengigkeiten).
 *
 * Verwendung:
 * @code
 * #include "clib_test.h"
 *
 * CLIB_TEST(addition_works)
 * {
 *     CLIB_EXPECT_EQ_INT(1 + 1, 2);
 * }
 *
 * CLIB_TEST_MAIN(
 *     CLIB_TEST_ENTRY(addition_works)
 * )
 * @endcode
 *
 * - CLIB_EXPECT_* meldet einen Fehler und laeuft weiter.
 * - CLIB_ASSERT_* meldet einen Fehler und beendet den aktuellen Test
 *   (per return; deshalb nur direkt in der Testfunktion verwenden).
 * - Programmargumente: ohne Argument laufen alle Tests; "--list" listet sie;
 *   jedes andere Argument waehlt Tests aus, deren Name es enthaelt.
 * - Exit-Code 0 = alle ausgewaehlten Tests bestanden, 1 = mindestens ein Fehler,
 *   2 = kein Test ausgewaehlt.
 */
#ifndef CLIB_TEST_H
#define CLIB_TEST_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Zustand des laufenden Tests (vom Framework verwaltet). */
typedef struct ClibTestContext
{
    const char *test_name;
    size_t failures;
} ClibTestContext;

typedef void (*ClibTestFunction)(ClibTestContext *clib_test_ctx);

/** Ein Eintrag der Testliste. */
typedef struct ClibTestCase
{
    const char *name;
    ClibTestFunction function;
} ClibTestCase;

/** Fuehrt die Tests aus; Rueckgabe ist der Exit-Code des Programms. */
int clib_test_run(const ClibTestCase *cases, size_t count, int argc, char **argv);

/** Meldet einen Fehlschlag (printf-Format). */
void clib_test_fail(ClibTestContext *ctx, const char *file, int line, const char *format, ...)
#if defined(__MINGW32__)
    /* MinGW: der Build setzt __USE_MINGW_ANSI_STDIO=1, also gelten GNU-Formate (%zu). */
    __attribute__((format(gnu_printf, 4, 5)))
#elif defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 4, 5)))
#endif
    ;

/* Vergleichshilfen; liefern true bei Erfolg und melden sonst den Fehler. */
bool clib_test_check_true(ClibTestContext *ctx, bool value, const char *expr,
                          const char *file, int line);
bool clib_test_check_int(ClibTestContext *ctx, long long actual, long long expected,
                         const char *actual_expr, const char *expected_expr, bool equal,
                         const char *file, int line);
bool clib_test_check_uint(ClibTestContext *ctx, unsigned long long actual,
                          unsigned long long expected, const char *actual_expr,
                          const char *expected_expr, const char *file, int line);
bool clib_test_check_double(ClibTestContext *ctx, double actual, double expected,
                            double tolerance, const char *actual_expr,
                            const char *expected_expr, const char *file, int line);
bool clib_test_check_str(ClibTestContext *ctx, const char *actual, const char *expected,
                         const char *actual_expr, const char *expected_expr,
                         const char *file, int line);
bool clib_test_check_mem(ClibTestContext *ctx, const void *actual, const void *expected,
                         size_t size, const char *actual_expr, const char *expected_expr,
                         const char *file, int line);
bool clib_test_check_ptr(ClibTestContext *ctx, const void *actual, const void *expected,
                         const char *actual_expr, const char *expected_expr, bool equal,
                         const char *file, int line);

/* ---- Testdefinition -------------------------------------------------- */

#define CLIB_TEST(name) static void name(ClibTestContext *clib_test_ctx)

#define CLIB_TEST_ENTRY(name) { #name, name }

#define CLIB_TEST_MAIN(...)                                                   \
    int main(int argc, char **argv)                                           \
    {                                                                         \
        static const ClibTestCase clib_test_cases_[] = { __VA_ARGS__ };       \
        return clib_test_run(clib_test_cases_,                                \
                             sizeof clib_test_cases_ / sizeof clib_test_cases_[0], \
                             argc, argv);                                     \
    }

/* ---- Erwartungen (laufen nach einem Fehler weiter) -------------------- */

#define CLIB_FAIL(...) clib_test_fail(clib_test_ctx, __FILE__, __LINE__, __VA_ARGS__)

#define CLIB_EXPECT_TRUE(expr) \
    ((void)clib_test_check_true(clib_test_ctx, (expr) ? true : false, #expr, __FILE__, __LINE__))
#define CLIB_EXPECT_FALSE(expr) \
    ((void)clib_test_check_true(clib_test_ctx, (expr) ? false : true, "!(" #expr ")", __FILE__, __LINE__))
#define CLIB_EXPECT_EQ_INT(actual, expected)                                            \
    ((void)clib_test_check_int(clib_test_ctx, (long long)(actual), (long long)(expected), \
                               #actual, #expected, true, __FILE__, __LINE__))
#define CLIB_EXPECT_NE_INT(actual, expected)                                            \
    ((void)clib_test_check_int(clib_test_ctx, (long long)(actual), (long long)(expected), \
                               #actual, #expected, false, __FILE__, __LINE__))
#define CLIB_EXPECT_EQ_UINT(actual, expected)                                     \
    ((void)clib_test_check_uint(clib_test_ctx, (unsigned long long)(actual),      \
                                (unsigned long long)(expected), #actual, #expected, \
                                __FILE__, __LINE__))
#define CLIB_EXPECT_NEAR(actual, expected, tolerance)                                    \
    ((void)clib_test_check_double(clib_test_ctx, (double)(actual), (double)(expected),   \
                                  (double)(tolerance), #actual, #expected, __FILE__, __LINE__))
#define CLIB_EXPECT_EQ_STR(actual, expected) \
    ((void)clib_test_check_str(clib_test_ctx, (actual), (expected), #actual, #expected, __FILE__, __LINE__))
#define CLIB_EXPECT_EQ_MEM(actual, expected, size)                                   \
    ((void)clib_test_check_mem(clib_test_ctx, (actual), (expected), (size), #actual, \
                               #expected, __FILE__, __LINE__))
#define CLIB_EXPECT_NULL(ptr) \
    ((void)clib_test_check_ptr(clib_test_ctx, (const void *)(ptr), NULL, #ptr, "NULL", true, __FILE__, __LINE__))
#define CLIB_EXPECT_NOT_NULL(ptr) \
    ((void)clib_test_check_ptr(clib_test_ctx, (const void *)(ptr), NULL, #ptr, "NULL", false, __FILE__, __LINE__))

/* ---- Zusicherungen (beenden den Test nach einem Fehler) --------------- */

#define CLIB_ASSERT_TRUE(expr)                                                              \
    do {                                                                                    \
        if (!clib_test_check_true(clib_test_ctx, (expr) ? true : false, #expr, __FILE__, __LINE__)) \
            return;                                                                         \
    } while (0)
#define CLIB_ASSERT_EQ_INT(actual, expected)                                                \
    do {                                                                                    \
        if (!clib_test_check_int(clib_test_ctx, (long long)(actual), (long long)(expected), \
                                 #actual, #expected, true, __FILE__, __LINE__))             \
            return;                                                                         \
    } while (0)
#define CLIB_ASSERT_EQ_UINT(actual, expected)                                         \
    do {                                                                              \
        if (!clib_test_check_uint(clib_test_ctx, (unsigned long long)(actual),        \
                                  (unsigned long long)(expected), #actual, #expected, \
                                  __FILE__, __LINE__))                                \
            return;                                                                   \
    } while (0)
#define CLIB_ASSERT_NOT_NULL(ptr)                                                     \
    do {                                                                              \
        if (!clib_test_check_ptr(clib_test_ctx, (const void *)(ptr), NULL, #ptr, "NULL", \
                                 false, __FILE__, __LINE__))                          \
            return;                                                                   \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* CLIB_TEST_H */
