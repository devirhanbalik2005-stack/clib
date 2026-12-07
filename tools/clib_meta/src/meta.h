/* Befehle von clib_meta. Jeder liefert den Exit-Code (0 ok, 1 Befund, 2 Bedienfehler). */
#ifndef CLIB_META_META_H
#define CLIB_META_META_H

#include "json.h"
#include "util.h"

#define CLIB_META_VERSION "0.1.0"

typedef struct CheckOptions
{
    const char *library_json;
    const char *root;            /* Ordner der Bibliothek */
    const char *core_json;       /* library.json von core (Statuscodes) */
    const char *categories_json; /* schemas/categories.json */
    const char *expect_name;
    const char *expect_version;
    const char *api_macro;       /* Standard: CLIB_<NAME>_API */
    StrList expect_depends;
    StrList expect_sources;
    StrList expect_examples;
    StrList public_headers;      /* relativ zur Wurzel, z. B. include/clib/core.h */
    StrList scan_files;          /* alle .c/.h unter include/ und src/ */
    StrList raw_alloc_allowed;
    StrList with_jsons;          /* library.json der Abhaengigkeiten */
    StrList known_tests;         /* in CTest registrierte Tests (Schema v3: "tests") */
    const char *tech_debt;       /* docs/TECH_DEBT.md (Schema v3: "known_issues") */
} CheckOptions;

int meta_check(const CheckOptions *options);

/* Erzeugt die Pruefdatei fuer den Compiler (Signaturen, Enum-Werte, Felder). */
int meta_gen_check(const char *library_json, const char *output_c);

typedef struct RegistryOptions
{
    StrList library_jsons;   /* Pfade zu library.json */
    StrList source_dirs;     /* gleiche Reihenfolge: Ordner relativ zur Projektwurzel */
    const char *clib_version;
    const char *output;      /* clib_registry.json */
    const char *v1_dir;      /* optional: Ordner fuer <modul>_registry.json (Format v1) */
} RegistryOptions;

int meta_registry(const RegistryOptions *options);

int meta_skeleton(const char *header, const char *api_macro, const char *header_name);

/* Gemeinsame Hilfen */
JsonValue *meta_load_json(const char *path, Diag *diag);
bool meta_is_semver(const char *text);

#endif
