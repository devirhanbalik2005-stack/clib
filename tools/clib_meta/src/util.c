#include "util.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static void out_of_memory(void)
{
    fputs("clib_meta: Speicher erschoepft\n", stderr);
    exit(2);
}

void *xmalloc(size_t size)
{
    void *p = malloc(size == 0 ? 1 : size);
    if (p == NULL)
        out_of_memory();
    return p;
}

void *xcalloc(size_t count, size_t size)
{
    void *p = calloc(count == 0 ? 1 : count, size == 0 ? 1 : size);
    if (p == NULL)
        out_of_memory();
    return p;
}

void *xrealloc(void *block, size_t size)
{
    void *p = realloc(block, size == 0 ? 1 : size);
    if (p == NULL)
        out_of_memory();
    return p;
}

char *xstrndup(const char *text, size_t length)
{
    char *copy = (char *)xmalloc(length + 1);
    memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

char *xstrdup(const char *text)
{
    return xstrndup(text, strlen(text));
}

/* ---- StrBuf -------------------------------------------------------------- */

void sb_init(StrBuf *b)
{
    b->data = NULL;
    b->length = 0;
    b->capacity = 0;
}

static void sb_reserve(StrBuf *b, size_t extra)
{
    if (b->length + extra + 1 > b->capacity)
    {
        size_t cap = b->capacity == 0 ? 64 : b->capacity;
        while (b->length + extra + 1 > cap)
            cap *= 2;
        b->data = (char *)xrealloc(b->data, cap);
        b->capacity = cap;
    }
}

void sb_putn(StrBuf *b, const char *text, size_t length)
{
    sb_reserve(b, length);
    memcpy(b->data + b->length, text, length);
    b->length += length;
    b->data[b->length] = '\0';
}

void sb_putc(StrBuf *b, char c)
{
    sb_putn(b, &c, 1);
}

void sb_puts(StrBuf *b, const char *text)
{
    sb_putn(b, text, strlen(text));
}

void sb_printf(StrBuf *b, const char *format, ...)
{
    va_list args;
    va_list copy;
    int needed;

    va_start(args, format);
    va_copy(copy, args);
    needed = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (needed > 0)
    {
        sb_reserve(b, (size_t)needed);
        vsnprintf(b->data + b->length, (size_t)needed + 1, format, args);
        b->length += (size_t)needed;
    }
    va_end(args);
}

char *sb_take(StrBuf *b)
{
    char *result = b->data != NULL ? b->data : xstrdup("");
    sb_init(b);
    return result;
}

void sb_free(StrBuf *b)
{
    free(b->data);
    sb_init(b);
}

/* ---- StrList ------------------------------------------------------------- */

void sl_init(StrList *l)
{
    l->items = NULL;
    l->count = 0;
    l->capacity = 0;
}

void sl_add(StrList *l, const char *text)
{
    if (l->count == l->capacity)
    {
        l->capacity = l->capacity == 0 ? 16 : l->capacity * 2;
        l->items = (char **)xrealloc(l->items, l->capacity * sizeof *l->items);
    }
    l->items[l->count++] = xstrdup(text);
}

bool sl_contains(const StrList *l, const char *text)
{
    size_t i;
    for (i = 0; i < l->count; i++)
    {
        if (strcmp(l->items[i], text) == 0)
            return true;
    }
    return false;
}

void sl_free(StrList *l)
{
    size_t i;
    for (i = 0; i < l->count; i++)
        free(l->items[i]);
    free(l->items);
    sl_init(l);
}

/* ---- Dateien ------------------------------------------------------------- */

char *read_file(const char *path, size_t *out_length)
{
    FILE *f = fopen(path, "rb");
    StrBuf b;
    char chunk[8192];
    size_t n;

    if (f == NULL)
        return NULL;
    sb_init(&b);
    while ((n = fread(chunk, 1, sizeof chunk, f)) > 0)
        sb_putn(&b, chunk, n);
    if (ferror(f))
    {
        fclose(f);
        sb_free(&b);
        return NULL;
    }
    fclose(f);
    if (out_length != NULL)
        *out_length = b.length;
    return sb_take(&b);
}

bool file_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return false;
    fclose(f);
    return true;
}

char *path_normalize(const char *path)
{
    char *copy = xstrdup(path);
    char *p;
    char *start;

    for (p = copy; *p != '\0'; p++)
    {
        if (*p == '\\')
            *p = '/';
    }
    start = copy;
    while (start[0] == '.' && start[1] == '/')
        start += 2;
    if (start != copy)
        memmove(copy, start, strlen(start) + 1);
    return copy;
}

char *path_join(const char *dir, const char *relative)
{
    StrBuf b;
    size_t n = strlen(dir);

    sb_init(&b);
    sb_puts(&b, dir);
    if (n > 0 && dir[n - 1] != '/' && dir[n - 1] != '\\')
        sb_putc(&b, '/');
    sb_puts(&b, relative);
    return sb_take(&b);
}

bool str_starts_with(const char *text, const char *prefix)
{
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

bool str_ends_with(const char *text, const char *suffix)
{
    size_t a = strlen(text);
    size_t b = strlen(suffix);
    return a >= b && strcmp(text + a - b, suffix) == 0;
}

/* ---- Meldungen ----------------------------------------------------------- */

static void diag_print(const char *kind, const char *file, int line, const char *code,
                       const char *format, va_list args) META_PRINTF(5, 0);

static void diag_print(const char *kind, const char *file, int line, const char *code,
                       const char *format, va_list args)
{
    if (line > 0)
        fprintf(stderr, "%s:%d: %s [%s]: ", file, line, kind, code);
    else
        fprintf(stderr, "%s: %s [%s]: ", file, kind, code);
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
}

void diag_error(Diag *d, const char *file, int line, const char *code, const char *format, ...)
{
    va_list args;
    d->errors++;
    va_start(args, format);
    diag_print("Fehler", file, line, code, format, args);
    va_end(args);
}

void diag_warning(Diag *d, const char *file, int line, const char *code, const char *format, ...)
{
    va_list args;
    d->warnings++;
    va_start(args, format);
    diag_print("Warnung", file, line, code, format, args);
    va_end(args);
}
