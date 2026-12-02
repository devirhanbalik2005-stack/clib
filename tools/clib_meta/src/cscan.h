/*
 * Einfacher Scanner fuer C-Header im clib-Stil. Er ist kein vollstaendiger
 * C-Parser: Er erkennt Deklarationen, die mit dem Export-Makro der Bibliothek
 * beginnen (z. B. CLIB_CORE_API), und zerlegt sie in Rueckgabetyp, Name und
 * Parameter. Die exakte Typpruefung uebernimmt danach der Compiler (gen-check).
 */
#ifndef CLIB_META_CSCAN_H
#define CLIB_META_CSCAN_H

#include <stdbool.h>
#include <stddef.h>

#include "util.h"

typedef struct CParam
{
    char *name;      /* NULL, wenn der Parameter keinen Namen hat */
    char *type;      /* kanonisch, ohne Namen, z. B. "const char *" oder "int [ ]" */
} CParam;

typedef struct CDecl
{
    char *name;
    char *return_type;   /* kanonisch */
    CParam *params;
    size_t param_count;
    bool variadic;
    int line;
    char *doc;           /* letzter Doku-Kommentar (ohne Rahmen) oder NULL */
} CDecl;

typedef struct CDeclList
{
    CDecl *items;
    size_t count;
    size_t capacity;
} CDeclList;

void cdecl_free(CDecl *decl);
void cdecl_list_free(CDeclList *list);

/* Kanonische Schreibweise eines Typs (Tokens mit genau einem Leerzeichen). */
char *ctype_canonical(const char *type);

/* Zerlegt "ret name(params)"; false bei Fehler (Meldung in error). */
bool cparse_signature(const char *signature, CDecl *out, char *error, size_t error_size);

/*
 * Liest alle Deklarationen mit @p api_macro aus @p text.
 * Probleme werden als Fehler mit @p display_name gemeldet.
 */
void cscan_declarations(const char *text, const char *display_name, const char *api_macro,
                        CDeclList *out, Diag *diag);

/* Ein #include mit Zeile. */
typedef struct CInclude
{
    char *path;
    int line;
} CInclude;

/* Sammelt alle #include "..." und #include <...>; Rueckgabe: Anzahl (Liste mit free freigeben). */
size_t cscan_includes(const char *text, CInclude **out_items);

/* Meldet Aufrufe von malloc/calloc/realloc/free ausserhalb von Kommentaren und Literalen. */
void cscan_raw_allocations(const char *text, const char *display_name, Diag *diag);

/* Extrahiert @brief und @param-Texte aus einem Doku-Kommentar (fuer skeleton). */
char *cdoc_brief(const char *doc);
char *cdoc_param(const char *doc, const char *param_name);

#endif
