#include "clib_test.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void clib_test_fail(ClibTestContext *ctx, const char *file, int line, const char *format, ...)
{
    va_list args;

    ctx->failures++;
    fprintf(stderr, "    FEHLER %s:%d: ", file, line);
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputc('\n', stderr);
}

bool clib_test_check_true(ClibTestContext *ctx, bool value, const char *expr,
                          const char *file, int line)
{
    if (!value)
    {
        clib_test_fail(ctx, file, line, "erwartet wahr: %s", expr);
    }
    return value;
}

bool clib_test_check_int(ClibTestContext *ctx, long long actual, long long expected,
                         const char *actual_expr, const char *expected_expr, bool equal,
                         const char *file, int line)
{
    bool ok = equal ? (actual == expected) : (actual != expected);
    if (!ok)
    {
        clib_test_fail(ctx, file, line, "%s %s %s (ist %lld, Vergleich %lld)", actual_expr,
                       equal ? "==" : "!=", expected_expr, actual, expected);
    }
    return ok;
}

bool clib_test_check_uint(ClibTestContext *ctx, unsigned long long actual,
                          unsigned long long expected, const char *actual_expr,
                          const char *expected_expr, const char *file, int line)
{
    if (actual != expected)
    {
        clib_test_fail(ctx, file, line, "%s == %s (ist %llu, erwartet %llu)", actual_expr,
                       expected_expr, actual, expected);
        return false;
    }
    return true;
}

bool clib_test_check_double(ClibTestContext *ctx, double actual, double expected,
                            double tolerance, const char *actual_expr,
                            const char *expected_expr, const char *file, int line)
{
    bool ok;

    if (isnan(expected))
    {
        ok = isnan(actual);
    }
    else
    {
        ok = fabs(actual - expected) <= tolerance;
    }
    if (!ok)
    {
        clib_test_fail(ctx, file, line, "%s ~ %s (ist %.17g, erwartet %.17g, Toleranz %g)",
                       actual_expr, expected_expr, actual, expected, tolerance);
    }
    return ok;
}

bool clib_test_check_str(ClibTestContext *ctx, const char *actual, const char *expected,
                         const char *actual_expr, const char *expected_expr,
                         const char *file, int line)
{
    bool ok;

    if (actual == NULL || expected == NULL)
    {
        ok = (actual == expected);
    }
    else
    {
        ok = (strcmp(actual, expected) == 0);
    }
    if (!ok)
    {
        clib_test_fail(ctx, file, line, "%s == %s (ist \"%s\", erwartet \"%s\")", actual_expr,
                       expected_expr, actual ? actual : "(NULL)",
                       expected ? expected : "(NULL)");
    }
    return ok;
}

bool clib_test_check_mem(ClibTestContext *ctx, const void *actual, const void *expected,
                         size_t size, const char *actual_expr, const char *expected_expr,
                         const char *file, int line)
{
    const unsigned char *a = (const unsigned char *)actual;
    const unsigned char *e = (const unsigned char *)expected;
    size_t i;

    if (size == 0)
    {
        return true;
    }
    if (a == NULL || e == NULL)
    {
        clib_test_fail(ctx, file, line, "%s / %s: NULL-Zeiger beim Speichervergleich",
                       actual_expr, expected_expr);
        return false;
    }
    for (i = 0; i < size; i++)
    {
        if (a[i] != e[i])
        {
            clib_test_fail(ctx, file, line,
                           "%s == %s: erster Unterschied bei Byte %zu (ist 0x%02X, erwartet 0x%02X)",
                           actual_expr, expected_expr, i, (unsigned)a[i], (unsigned)e[i]);
            return false;
        }
    }
    return true;
}

bool clib_test_check_ptr(ClibTestContext *ctx, const void *actual, const void *expected,
                         const char *actual_expr, const char *expected_expr, bool equal,
                         const char *file, int line)
{
    bool ok = equal ? (actual == expected) : (actual != expected);
    if (!ok)
    {
        clib_test_fail(ctx, file, line, "%s %s %s", actual_expr, equal ? "==" : "!=",
                       expected_expr);
    }
    return ok;
}

static bool clib_test_selected(const char *name, int argc, char **argv)
{
    int i;
    bool any_filter = false;

    for (i = 1; i < argc; i++)
    {
        if (argv[i][0] == '-')
        {
            continue;
        }
        any_filter = true;
        if (strstr(name, argv[i]) != NULL)
        {
            return true;
        }
    }
    return !any_filter;
}

int clib_test_run(const ClibTestCase *cases, size_t count, int argc, char **argv)
{
    size_t i;
    size_t run = 0;
    size_t failed = 0;
    int a;

    for (a = 1; a < argc; a++)
    {
        if (strcmp(argv[a], "--list") == 0)
        {
            for (i = 0; i < count; i++)
            {
                printf("%s\n", cases[i].name);
            }
            return 0;
        }
    }

    for (i = 0; i < count; i++)
    {
        ClibTestContext ctx;

        if (!clib_test_selected(cases[i].name, argc, argv))
        {
            continue;
        }
        ctx.test_name = cases[i].name;
        ctx.failures = 0;

        printf("[ RUN  ] %s\n", cases[i].name);
        fflush(stdout);
        cases[i].function(&ctx);
        fflush(stderr);
        run++;
        if (ctx.failures == 0)
        {
            printf("[  OK  ] %s\n", cases[i].name);
        }
        else
        {
            failed++;
            printf("[FEHLER] %s (%zu Fehler)\n", cases[i].name, ctx.failures);
        }
        fflush(stdout);
    }

    if (run == 0)
    {
        printf("Kein Test ausgewaehlt.\n");
        return 2;
    }
    printf("%zu Test(s), %zu bestanden, %zu fehlgeschlagen\n", run, run - failed, failed);
    return failed == 0 ? 0 : 1;
}
