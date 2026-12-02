/* Hilfsfunktionen fuer clib_meta: Speicher, Zeichenketten, Dateien, Meldungen. */
#ifndef CLIB_META_UTIL_H
#define CLIB_META_UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#if defined(__MINGW32__)
#  define META_PRINTF(fmt, args) __attribute__((format(gnu_printf, fmt, args)))
#elif defined(__GNUC__) || defined(__clang__)
#  define META_PRINTF(fmt, args) __attribute__((format(printf, fmt, args)))
#else
#  define META_PRINTF(fmt, args)
#endif

/* Speicher: bei Mangel Meldung und Programmende mit Code 2 (Werkzeug, keine Bibliothek). */
void *xmalloc(size_t size);
void *xcalloc(size_t count, size_t size);
void *xrealloc(void *block, size_t size);
char *xstrdup(const char *text);
char *xstrndup(const char *text, size_t length);

/* Wachsende Zeichenkette */
typedef struct StrBuf
{
    char *data;
    size_t length;
    size_t capacity;
} StrBuf;

void sb_init(StrBuf *b);
void sb_putc(StrBuf *b, char c);
void sb_puts(StrBuf *b, const char *text);
void sb_putn(StrBuf *b, const char *text, size_t length);
void sb_printf(StrBuf *b, const char *format, ...) META_PRINTF(2, 3);
char *sb_take(StrBuf *b); /* uebergibt den Inhalt, b ist danach leer */
void sb_free(StrBuf *b);

/* Liste von Zeichenketten */
typedef struct StrList
{
    char **items;
    size_t count;
    size_t capacity;
} StrList;

void sl_init(StrList *l);
void sl_add(StrList *l, const char *text);
bool sl_contains(const StrList *l, const char *text);
void sl_free(StrList *l);

/* Dateien und Pfade */
char *read_file(const char *path, size_t *out_length); /* NULL bei Fehler */
bool file_exists(const char *path);
char *path_normalize(const char *path);               /* '\' -> '/', "./" entfernen */
char *path_join(const char *dir, const char *relative);
bool str_starts_with(const char *text, const char *prefix);
bool str_ends_with(const char *text, const char *suffix);

/* Meldungen im Format "<datei>:<zeile>: Fehler [CODE]: <text>" */
typedef struct Diag
{
    size_t errors;
    size_t warnings;
} Diag;

void diag_error(Diag *d, const char *file, int line, const char *code, const char *format, ...)
    META_PRINTF(5, 6);
void diag_warning(Diag *d, const char *file, int line, const char *code, const char *format, ...)
    META_PRINTF(5, 6);

#endif
