/* clib_meta check: library.json gegen Header, Quellen und CMake-Angaben pruefen. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "cscan.h"
#include "meta.h"

typedef struct Ctx
{
    Diag diag;
    const char *file;   /* Anzeigename der library.json */
    const CheckOptions *opt;
    JsonValue *lib;
    const char *name;
    StrList status_codes;
    StrList categories;
    StrList known_functions; /* eigene + aus --with */
    int schema_version;      /* 2 oder 3; 0 wenn ungueltig */
    StrList tech_debt_ids;   /* IDs aus --tech-debt (docs/TECH_DEBT.md) */
    bool tech_debt_loaded;
} Ctx;

/* ---- gemeinsame Hilfen ------------------------------------------------------ */

JsonValue *meta_load_json(const char *path, Diag *diag)
{
    size_t length = 0;
    char *text = read_file(path, &length);
    char error[256];
    JsonValue *value;

    if (text == NULL)
    {
        diag_error(diag, path, 0, "META-IO", "Datei kann nicht gelesen werden");
        return NULL;
    }
    value = json_parse(text, length, error, sizeof error);
    free(text);
    if (value == NULL)
        diag_error(diag, path, 0, "META-JSON", "kein gueltiges JSON: %s", error);
    return value;
}

bool meta_is_semver(const char *text)
{
    int parts = 0;
    const char *p = text;

    while (*p != '\0')
    {
        if (!isdigit((unsigned char)*p))
            return false;
        if (*p == '0' && isdigit((unsigned char)p[1]))
            return false; /* keine fuehrenden Nullen */
        while (isdigit((unsigned char)*p))
            p++;
        parts++;
        if (*p == '.')
            p++;
        else if (*p != '\0')
            return false;
    }
    return parts == 3 && p > text && p[-1] != '.';
}

static int line_of(const JsonValue *v)
{
    return v != NULL ? v->line : 0;
}

static const char *req_string(Ctx *c, const JsonValue *obj, const char *key, const char *where,
                              bool non_empty)
{
    const JsonValue *v = json_get(obj, key);
    if (v == NULL)
    {
        diag_error(&c->diag, c->file, line_of(obj), "META-SCHEMA", "%s: Feld \"%s\" fehlt", where, key);
        return NULL;
    }
    if (v->type != JSON_STRING)
    {
        diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"%s\" muss eine Zeichenkette sein",
                   where, key);
        return NULL;
    }
    if (non_empty && v->text[0] == '\0')
    {
        diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"%s\" darf nicht leer sein",
                   where, key);
        return NULL;
    }
    return v->text;
}

static const JsonValue *req_array(Ctx *c, const JsonValue *obj, const char *key, const char *where,
                                  bool optional)
{
    const JsonValue *v = json_get(obj, key);
    if (v == NULL)
    {
        if (!optional)
            diag_error(&c->diag, c->file, line_of(obj), "META-SCHEMA", "%s: Feld \"%s\" fehlt", where, key);
        return NULL;
    }
    if (v->type != JSON_ARRAY)
    {
        diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"%s\" muss ein Array sein", where, key);
        return NULL;
    }
    return v;
}

/* Array aus Zeichenketten in eine Liste uebernehmen; meldet Nicht-Zeichenketten. */
static void string_array(Ctx *c, const JsonValue *array, const char *where, const char *key,
                         StrList *out)
{
    size_t i;
    if (array == NULL)
        return;
    for (i = 0; i < array->count; i++)
    {
        const JsonValue *v = array->items[i];
        if (v->type != JSON_STRING || v->text[0] == '\0')
        {
            diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA",
                       "%s: \"%s\" darf nur nicht-leere Zeichenketten enthalten", where, key);
            continue;
        }
        if (sl_contains(out, v->text))
        {
            diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"%s\" enthaelt \"%s\" doppelt",
                       where, key, v->text);
            continue;
        }
        sl_add(out, v->text);
    }
}

static bool in_set(const char *value, const char *const *allowed)
{
    size_t i;
    for (i = 0; allowed[i] != NULL; i++)
        if (strcmp(value, allowed[i]) == 0)
            return true;
    return false;
}

static void check_enum_field(Ctx *c, const JsonValue *obj, const char *key, const char *where,
                             const char *const *allowed, bool optional)
{
    const JsonValue *v = json_get(obj, key);
    if (v == NULL && optional)
        return;
    if (v == NULL || v->type != JSON_STRING)
    {
        diag_error(&c->diag, c->file, line_of(v != NULL ? v : obj), "META-SCHEMA",
                   "%s: \"%s\" fehlt oder ist keine Zeichenkette", where, key);
        return;
    }
    if (!in_set(v->text, allowed))
    {
        StrBuf b;
        size_t i;
        sb_init(&b);
        for (i = 0; allowed[i] != NULL; i++)
            sb_printf(&b, "%s%s", i > 0 ? ", " : "", allowed[i]);
        diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"%s\" = \"%s\" nicht erlaubt (%s)",
                   where, key, v->text, b.data);
        sb_free(&b);
    }
}

/* Vergleicht zwei Mengen; meldet fehlende und ueberzaehlige Eintraege. */
static void compare_sets(Ctx *c, const StrList *json_values, const StrList *expected, int line,
                         const char *code, const char *what, const char *expected_source)
{
    size_t i;
    for (i = 0; i < expected->count; i++)
    {
        if (!sl_contains(json_values, expected->items[i]))
            diag_error(&c->diag, c->file, line, code, "%s: \"%s\" fehlt in library.json (laut %s)", what,
                       expected->items[i], expected_source);
    }
    for (i = 0; i < json_values->count; i++)
    {
        if (!sl_contains(expected, json_values->items[i]))
            diag_error(&c->diag, c->file, line, code, "%s: \"%s\" steht in library.json, aber nicht in %s",
                       what, json_values->items[i], expected_source);
    }
}

static void normalize_list(const StrList *in, const char *strip_prefix, StrList *out)
{
    size_t i;
    for (i = 0; i < in->count; i++)
    {
        char *n = path_normalize(in->items[i]);
        const char *p = n;
        if (strip_prefix != NULL && str_starts_with(p, strip_prefix))
            p += strlen(strip_prefix);
        if (!sl_contains(out, p))
            sl_add(out, p);
        free(n);
    }
}

/* ---- Referenzdaten: Statuscodes, Kategorien, Funktionen anderer Bibliotheken -- */

static void load_status_codes(Ctx *c)
{
    Diag d = {0, 0};
    const char *path = c->opt->core_json != NULL ? c->opt->core_json : c->opt->library_json;
    JsonValue *core = meta_load_json(path, &d);
    const JsonValue *types;
    size_t i;
    size_t k;

    c->diag.errors += d.errors;
    if (core == NULL)
        return;
    types = json_get(core, "types");
    for (i = 0; types != NULL && i < types->count; i++)
    {
        const char *name = json_get_string(types->items[i], "name");
        const JsonValue *values = json_get(types->items[i], "values");
        if (name == NULL || strcmp(name, "ClibStatus") != 0 || values == NULL)
            continue;
        for (k = 0; k < values->count; k++)
        {
            const char *code = json_get_string(values->items[k], "name");
            if (code != NULL)
                sl_add(&c->status_codes, code);
        }
    }
    if (c->status_codes.count == 0)
        diag_error(&c->diag, path, 0, "META-SCHEMA", "Typ ClibStatus mit Werten fehlt in der core-Metadatei");
    json_free(core);
}

static void load_categories(Ctx *c)
{
    Diag d = {0, 0};
    JsonValue *root;
    const JsonValue *list;
    size_t i;

    if (c->opt->categories_json == NULL)
    {
        diag_error(&c->diag, c->file, 0, "META-USAGE", "--categories fehlt");
        return;
    }
    root = meta_load_json(c->opt->categories_json, &d);
    c->diag.errors += d.errors;
    if (root == NULL)
        return;
    list = json_get(root, "categories");
    for (i = 0; list != NULL && i < list->count; i++)
    {
        const char *id = json_get_string(list->items[i], "id");
        if (id != NULL)
            sl_add(&c->categories, id);
    }
    json_free(root);
}

static void collect_function_names(const JsonValue *lib, StrList *out)
{
    const JsonValue *functions = json_get(lib, "functions");
    size_t i;
    for (i = 0; functions != NULL && i < functions->count; i++)
    {
        const char *name = json_get_string(functions->items[i], "name");
        if (name != NULL && !sl_contains(out, name))
            sl_add(out, name);
    }
}

/* ---- Bibliotheksebene -------------------------------------------------------- */

static void check_library_fields(Ctx *c, StrList *headers)
{
    const JsonValue *lib = c->lib;
    const JsonValue *sv = json_get(lib, "schema_version");
    const char *version;
    const char *target;
    const char *include;
    StrList list;
    StrList expected;
    size_t i;

    if (sv != NULL && json_is_integer(sv) && (sv->number == 2.0 || sv->number == 3.0))
        c->schema_version = (int)sv->number;
    else
        diag_error(&c->diag, c->file, line_of(sv != NULL ? sv : lib), "META-SCHEMA",
                   "\"schema_version\" muss 2 oder 3 sein");

    c->name = req_string(c, lib, "library", "Bibliothek", true);
    if (c->name != NULL && c->opt->expect_name != NULL && strcmp(c->name, c->opt->expect_name) != 0)
        diag_error(&c->diag, c->file, line_of(json_get(lib, "library")), "META-NAME",
                   "Bibliothek heisst \"%s\", CMake erwartet \"%s\"", c->name, c->opt->expect_name);

    version = req_string(c, lib, "version", "Bibliothek", true);
    if (version != NULL && !meta_is_semver(version))
        diag_error(&c->diag, c->file, line_of(json_get(lib, "version")), "META-VERSION",
                   "Version \"%s\" ist nicht im Format x.y.z", version);
    if (version != NULL && c->opt->expect_version != NULL && strcmp(version, c->opt->expect_version) != 0)
        diag_error(&c->diag, c->file, line_of(json_get(lib, "version")), "META-VERSION",
                   "Version %s weicht von CMake (%s) ab", version, c->opt->expect_version);

    req_string(c, lib, "description", "Bibliothek", true);

    target = req_string(c, lib, "cmake_target", "Bibliothek", true);
    if (target != NULL && c->name != NULL)
    {
        StrBuf b;
        sb_init(&b);
        sb_printf(&b, "clib::%s", c->name);
        if (strcmp(target, b.data) != 0)
            diag_error(&c->diag, c->file, line_of(json_get(lib, "cmake_target")), "META-SCHEMA",
                       "cmake_target muss \"%s\" sein", b.data);
        sb_free(&b);
    }

    /* Praefixe */
    sl_init(&list);
    string_array(c, req_array(c, lib, "prefixes", "Bibliothek", false), "Bibliothek", "prefixes", &list);
    sl_free(&list);

    /* Header */
    string_array(c, req_array(c, lib, "headers", "Bibliothek", false), "Bibliothek", "headers", headers);
    include = req_string(c, lib, "include", "Bibliothek", true);
    if (include != NULL && !sl_contains(headers, include))
        diag_error(&c->diag, c->file, line_of(json_get(lib, "include")), "META-HEADERS",
                   "Haupt-Header \"%s\" fehlt in \"headers\"", include);
    sl_init(&expected);
    normalize_list(&c->opt->public_headers, "include/", &expected);
    compare_sets(c, headers, &expected, line_of(json_get(lib, "headers")), "META-HEADERS",
                 "Oeffentlicher Header", "include/ der Bibliothek");
    sl_free(&expected);
    sl_init(&list);
    string_array(c, req_array(c, lib, "generated_headers", "Bibliothek", true), "Bibliothek",
                 "generated_headers", &list);
    sl_free(&list);

    /* Quellen */
    sl_init(&list);
    sl_init(&expected);
    string_array(c, req_array(c, lib, "sources", "Bibliothek", false), "Bibliothek", "sources", &list);
    normalize_list(&c->opt->expect_sources, NULL, &expected);
    compare_sets(c, &list, &expected, line_of(json_get(lib, "sources")), "META-SOURCES", "Quelldatei",
                 "CMake SOURCES");
    for (i = 0; i < list.count; i++)
    {
        char *p = path_join(c->opt->root, list.items[i]);
        if (!file_exists(p))
            diag_error(&c->diag, c->file, line_of(json_get(lib, "sources")), "META-SOURCES",
                       "Quelldatei \"%s\" existiert nicht", list.items[i]);
        free(p);
    }
    sl_free(&list);
    sl_free(&expected);

    /* Abhaengigkeiten */
    sl_init(&list);
    string_array(c, req_array(c, lib, "depends", "Bibliothek", false), "Bibliothek", "depends", &list);
    if (c->name != NULL && sl_contains(&list, c->name))
        diag_error(&c->diag, c->file, line_of(json_get(lib, "depends")), "META-DEPENDS",
                   "Bibliothek haengt von sich selbst ab");
    compare_sets(c, &list, &c->opt->expect_depends, line_of(json_get(lib, "depends")), "META-DEPENDS",
                 "Abhaengigkeit", "CMake DEPENDS");
    sl_free(&list);

    sl_init(&list);
    string_array(c, req_array(c, lib, "system_libs", "Bibliothek", false), "Bibliothek", "system_libs", &list);
    sl_free(&list);

    /* Kategorien */
    sl_init(&list);
    string_array(c, req_array(c, lib, "categories", "Bibliothek", false), "Bibliothek", "categories", &list);
    for (i = 0; i < list.count; i++)
    {
        if (!sl_contains(&c->categories, list.items[i]))
            diag_error(&c->diag, c->file, line_of(json_get(lib, "categories")), "META-CATEGORY",
                       "Kategorie \"%s\" steht nicht in schemas/categories.json", list.items[i]);
    }
    sl_free(&list);
}

static void check_types(Ctx *c, const StrList *headers)
{
    static const char *const kinds[] = {"enum", "struct", "opaque", "typedef", NULL};
    const JsonValue *types = req_array(c, c->lib, "types", "Bibliothek", true);
    StrList names;
    size_t i;
    size_t k;

    if (types == NULL)
        return;
    sl_init(&names);
    for (i = 0; i < types->count; i++)
    {
        const JsonValue *t = types->items[i];
        const char *name = req_string(c, t, "name", "Typ", true);
        const char *kind = json_get_string(t, "kind");
        const char *header = req_string(c, t, "header", name != NULL ? name : "Typ", true);
        const JsonValue *members;

        if (name == NULL)
            continue;
        if (sl_contains(&names, name))
            diag_error(&c->diag, c->file, line_of(t), "META-DUP", "Typ %s doppelt", name);
        sl_add(&names, name);
        check_enum_field(c, t, "kind", name, kinds, false);
        req_string(c, t, "description", name, true);
        if (header != NULL && !sl_contains(headers, header))
            diag_error(&c->diag, c->file, line_of(json_get(t, "header")), "META-HEADERS",
                       "%s: Header \"%s\" steht nicht in \"headers\"", name, header);
        if (kind != NULL && strcmp(kind, "enum") == 0)
        {
            members = req_array(c, t, "values", name, false);
            for (k = 0; members != NULL && k < members->count; k++)
            {
                const JsonValue *m = members->items[k];
                req_string(c, m, "name", name, true);
                req_string(c, m, "description", name, true);
                if (!json_is_integer(json_get(m, "value")))
                    diag_error(&c->diag, c->file, line_of(m), "META-SCHEMA",
                               "%s: Enum-Wert ohne ganzzahliges \"value\"", name);
            }
        }
        else if (kind != NULL && strcmp(kind, "struct") == 0)
        {
            members = req_array(c, t, "fields", name, false);
            for (k = 0; members != NULL && k < members->count; k++)
            {
                const JsonValue *m = members->items[k];
                req_string(c, m, "name", name, true);
                req_string(c, m, "type", name, true);
                req_string(c, m, "description", name, true);
            }
        }
    }
    sl_free(&names);
}

/* ---- Funktionen ----------------------------------------------------------------- */

static const char *const k_directions[] = {"in", "out", "inout", NULL};
static const char *const k_ownership[] = {"none", "borrowed", "transfer", "caller-buffer", NULL};
static const char *const k_side_effects[] = {"none", "modifies_input", "allocates", "deallocates",
                                             "io", "global_state", NULL};
static const char *const k_thread_safety[] = {"reentrant", "object_not_shared", "not_thread_safe", NULL};
static const char *const k_stability[] = {"stable", "experimental", "deprecated", NULL};

static bool is_legacy(const JsonValue *fn)
{
    const JsonValue *v = json_get(fn, "legacy");
    return v != NULL && v->type == JSON_BOOL && v->boolean;
}

static void check_string_list_field(Ctx *c, const JsonValue *fn, const char *key, const char *name,
                                    bool optional, size_t min_count)
{
    const JsonValue *a = req_array(c, fn, key, name, optional);
    StrList tmp;
    if (a == NULL)
        return;
    sl_init(&tmp);
    string_array(c, a, name, key, &tmp);
    if (tmp.count < min_count)
        diag_error(&c->diag, c->file, line_of(a), "META-SCHEMA", "%s: \"%s\" braucht mindestens %zu Eintraege",
                   name, key, min_count);
    sl_free(&tmp);
}

static void check_reference(Ctx *c, const JsonValue *v, const char *fn_name, const char *field)
{
    if (v == NULL || v->type != JSON_STRING)
        return;
    if (!sl_contains(&c->known_functions, v->text))
        diag_error(&c->diag, c->file, line_of(v), "META-REF",
                   "%s: \"%s\" verweist auf unbekannte Funktion \"%s\"", fn_name, field, v->text);
}

/* ---- Schema v3: platforms, tests, known_issues ---------------------------------- */

static const char *const k_platforms[] = {"windows", "linux", "macos", NULL};
static const char *const k_platform_status[] = {"supported", "untested", "unsupported", NULL};
static const char *const k_severity[] = {"high", "medium", "low", NULL};
static const char *const k_v3_fields[] = {"platforms", "tests", "known_issues", NULL};

/* ID wie TD-05: Grossbuchstaben, Bindestrich, Ziffern. */
static bool is_issue_id(const char *text)
{
    const char *p = text;
    if (!isupper((unsigned char)*p))
        return false;
    while (isupper((unsigned char)*p))
        p++;
    if (*p++ != '-' || !isdigit((unsigned char)*p))
        return false;
    while (isdigit((unsigned char)*p))
        p++;
    return *p == '\0';
}

/* Liest die IDs aus der ersten Spalte der Tabellen in TECH_DEBT.md ("| TD-05 | ..."). */
static void load_tech_debt(Ctx *c)
{
    size_t length = 0;
    char *text;
    char *line;

    c->tech_debt_loaded = true;
    if (c->opt->tech_debt == NULL)
        return;
    text = read_file(c->opt->tech_debt, &length);
    if (text == NULL)
    {
        diag_error(&c->diag, c->opt->tech_debt, 0, "META-IO", "Datei kann nicht gelesen werden");
        return;
    }
    line = text;
    while (line != NULL && *line != '\0')
    {
        char *next = strchr(line, '\n');
        if (next != NULL)
            *next++ = '\0';
        if (line[0] == '|')
        {
            char *start = line + 1;
            char *end;
            while (*start == ' ')
                start++;
            end = strchr(start, '|');
            if (end != NULL)
            {
                while (end > start && (end[-1] == ' ' || end[-1] == '\r'))
                    end--;
                *end = '\0';
                if (is_issue_id(start) && !sl_contains(&c->tech_debt_ids, start))
                    sl_add(&c->tech_debt_ids, start);
            }
        }
        line = next;
    }
    free(text);
}

static void check_platforms(Ctx *c, const JsonValue *v, const char *name)
{
    size_t i;
    if (v->type != JSON_OBJECT || v->count == 0)
    {
        diag_error(&c->diag, c->file, line_of(v), "META-PLATFORM",
                   "%s: \"platforms\" muss ein nicht leeres Objekt sein", name);
        return;
    }
    for (i = 0; i < v->count; i++)
    {
        const JsonValue *status = v->items[i];
        if (!in_set(v->keys[i], k_platforms))
            diag_error(&c->diag, c->file, line_of(status), "META-PLATFORM",
                       "%s: unbekannte Plattform \"%s\" (windows, linux, macos)", name, v->keys[i]);
        else if (status->type != JSON_STRING || !in_set(status->text, k_platform_status))
            diag_error(&c->diag, c->file, line_of(status), "META-PLATFORM",
                       "%s: Plattform \"%s\" hat keinen erlaubten Wert (supported, untested, unsupported)", name,
                       v->keys[i]);
    }
}

static void check_tests(Ctx *c, const JsonValue *v, const char *name)
{
    StrList tests;
    size_t i;

    if (v->type != JSON_ARRAY || v->count == 0)
    {
        diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA",
                   "%s: \"tests\" muss ein nicht leeres Array sein", name);
        return;
    }
    sl_init(&tests);
    string_array(c, v, name, "tests", &tests);
    for (i = 0; i < tests.count; i++)
        if (!sl_contains(&c->opt->known_tests, tests.items[i]))
            diag_error(&c->diag, c->file, line_of(v), "META-TEST",
                       "%s: Test \"%s\" ist in CTest nicht registriert", name, tests.items[i]);
    sl_free(&tests);
}

static void check_known_issues(Ctx *c, const JsonValue *v, const char *name)
{
    size_t i;
    size_t k;

    if (v->type != JSON_ARRAY)
    {
        diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"known_issues\" muss ein Array sein", name);
        return;
    }
    if (!c->tech_debt_loaded)
        load_tech_debt(c);
    for (i = 0; i < v->count; i++)
    {
        const JsonValue *issue = v->items[i];
        const char *id;
        if (issue->type != JSON_OBJECT)
        {
            diag_error(&c->diag, c->file, line_of(issue), "META-SCHEMA",
                       "%s: Eintrag in \"known_issues\" ist kein Objekt", name);
            continue;
        }
        for (k = 0; k < issue->count; k++)
            if (strcmp(issue->keys[k], "id") != 0 && strcmp(issue->keys[k], "severity") != 0 &&
                strcmp(issue->keys[k], "summary") != 0)
                diag_error(&c->diag, c->file, line_of(issue->items[k]), "META-SCHEMA",
                           "%s: unbekanntes Feld \"%s\" in \"known_issues\"", name, issue->keys[k]);
        check_enum_field(c, issue, "severity", name, k_severity, false);
        req_string(c, issue, "summary", name, true);
        id = req_string(c, issue, "id", name, true);
        if (id == NULL)
            continue;
        if (!is_issue_id(id))
            diag_error(&c->diag, c->file, line_of(json_get(issue, "id")), "META-ISSUE",
                       "%s: \"%s\" ist keine gueltige ID (Form TD-05)", name, id);
        else if (c->opt->tech_debt == NULL)
            diag_error(&c->diag, c->file, line_of(json_get(issue, "id")), "META-ISSUE",
                       "%s: \"%s\" kann nicht geprueft werden (--tech-debt fehlt)", name, id);
        else if (!sl_contains(&c->tech_debt_ids, id))
            diag_error(&c->diag, c->file, line_of(json_get(issue, "id")), "META-ISSUE",
                       "%s: \"%s\" steht nicht in %s", name, id, c->opt->tech_debt);
    }
}

static void check_v3_fields(Ctx *c, const JsonValue *fn, const char *name)
{
    const JsonValue *v;
    size_t i;

    if (c->schema_version != 3)
    {
        for (i = 0; k_v3_fields[i] != NULL; i++)
            if ((v = json_get(fn, k_v3_fields[i])) != NULL)
                diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA",
                           "%s: \"%s\" gibt es erst ab \"schema_version\": 3", name, k_v3_fields[i]);
        return;
    }
    if ((v = json_get(fn, "platforms")) != NULL)
        check_platforms(c, v, name);
    if ((v = json_get(fn, "tests")) != NULL)
        check_tests(c, v, name);
    if ((v = json_get(fn, "known_issues")) != NULL)
        check_known_issues(c, v, name);
}

static void check_function(Ctx *c, const JsonValue *fn, const StrList *headers, StrList *seen,
                           const StrList *examples)
{
    const char *name = req_string(c, fn, "name", "Funktion", true);
    const char *signature;
    const char *header;
    const char *category;
    const char *since;
    const JsonValue *params;
    const JsonValue *returns;
    const JsonValue *errors;
    const JsonValue *v;
    CDecl sig;
    char error[256];
    size_t i;
    bool legacy = is_legacy(fn);

    if (name == NULL)
        return;
    if (sl_contains(seen, name))
    {
        diag_error(&c->diag, c->file, line_of(fn), "META-DUP", "Funktion %s doppelt", name);
        return;
    }
    sl_add(seen, name);

    /* Praefix-Regel fuer neue API */
    if (!legacy)
    {
        const JsonValue *prefixes = json_get(c->lib, "prefixes");
        bool ok = false;
        for (i = 0; prefixes != NULL && i < prefixes->count; i++)
            if (prefixes->items[i]->type == JSON_STRING && str_starts_with(name, prefixes->items[i]->text))
                ok = true;
        if (!ok)
            diag_error(&c->diag, c->file, line_of(fn), "META-NAME",
                       "%s: Name beginnt mit keinem Praefix aus \"prefixes\"", name);
    }

    req_string(c, fn, "description", name, true);
    category = req_string(c, fn, "category", name, true);
    if (category != NULL && !sl_contains(&c->categories, category))
        diag_error(&c->diag, c->file, line_of(json_get(fn, "category")), "META-CATEGORY",
                   "%s: Kategorie \"%s\" steht nicht in schemas/categories.json", name, category);
    header = req_string(c, fn, "header", name, true);
    if (header != NULL && !sl_contains(headers, header))
        diag_error(&c->diag, c->file, line_of(json_get(fn, "header")), "META-HEADERS",
                   "%s: Header \"%s\" steht nicht in \"headers\"", name, header);

    check_enum_field(c, fn, "thread_safety", name, k_thread_safety, false);
    check_enum_field(c, fn, "stability", name, k_stability, false);
    check_v3_fields(c, fn, name);
    since = req_string(c, fn, "since", name, true);
    if (since != NULL && !meta_is_semver(since))
        diag_error(&c->diag, c->file, line_of(json_get(fn, "since")), "META-VERSION",
                   "%s: \"since\" = \"%s\" ist nicht im Format x.y.z", name, since);

    check_string_list_field(c, fn, "tags", name, false, 2);
    check_string_list_field(c, fn, "aliases", name, false, 0);
    check_string_list_field(c, fn, "preconditions", name, true, 0);
    check_string_list_field(c, fn, "postconditions", name, true, 0);
    check_string_list_field(c, fn, "use_when", name, true, 0);
    check_string_list_field(c, fn, "avoid_when", name, true, 0);
    check_string_list_field(c, fn, "see_also", name, true, 0);
    check_string_list_field(c, fn, "legacy_names", name, true, 0);

    v = req_array(c, fn, "side_effects", name, false);
    if (v != NULL)
    {
        if (v->count == 0)
            diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"side_effects\" ist leer (\"none\" angeben)",
                       name);
        for (i = 0; i < v->count; i++)
        {
            if (v->items[i]->type != JSON_STRING || !in_set(v->items[i]->text, k_side_effects))
                diag_error(&c->diag, c->file, line_of(v->items[i]), "META-SCHEMA",
                           "%s: unbekannter Eintrag in \"side_effects\"", name);
        }
    }

    v = json_get(fn, "complexity");
    if (v != NULL)
    {
        if (v->type != JSON_OBJECT)
            diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"complexity\" muss ein Objekt sein", name);
        else
        {
            req_string(c, v, "time", name, true);
            req_string(c, v, "space", name, true);
        }
    }

    /* Beispiel */
    v = json_get(fn, "example");
    if (v == NULL && !legacy)
    {
        diag_error(&c->diag, c->file, line_of(fn), "META-EXAMPLE", "%s: \"example\" fehlt (Pflicht fuer neue API)",
                   name);
    }
    else if (v != NULL)
    {
        if (v->type != JSON_STRING)
            diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA", "%s: \"example\" muss ein Pfad sein", name);
        else
        {
            char *p = path_join(c->opt->root, v->text);
            if (!file_exists(p))
                diag_error(&c->diag, c->file, line_of(v), "META-EXAMPLE", "%s: Beispiel \"%s\" existiert nicht",
                           name, v->text);
            else if (!sl_contains(examples, v->text))
                diag_error(&c->diag, c->file, line_of(v), "META-EXAMPLE",
                           "%s: Beispiel \"%s\" ist nicht in CMake EXAMPLES eingetragen (laeuft nicht als Test)",
                           name, v->text);
            free(p);
        }
    }

    /* Verweise */
    check_reference(c, json_get(fn, "replaced_by"), name, "replaced_by");
    v = json_get(fn, "see_also");
    for (i = 0; v != NULL && v->type == JSON_ARRAY && i < v->count; i++)
        check_reference(c, v->items[i], name, "see_also");
    v = json_get(fn, "lifecycle");
    if (v != NULL)
    {
        const JsonValue *req = json_get(v, "requires");
        for (i = 0; req != NULL && req->type == JSON_ARRAY && i < req->count; i++)
            check_reference(c, req->items[i], name, "lifecycle.requires");
        check_reference(c, json_get(v, "release_with"), name, "lifecycle.release_with");
    }
    v = json_get(fn, "legacy_names");
    for (i = 0; v != NULL && v->type == JSON_ARRAY && i < v->count; i++)
        check_reference(c, v->items[i], name, "legacy_names");

    /* Rueckgabe und Fehler */
    returns = json_get(fn, "returns");
    if (returns == NULL || returns->type != JSON_OBJECT)
        diag_error(&c->diag, c->file, line_of(returns != NULL ? returns : fn), "META-SCHEMA",
                   "%s: \"returns\" fehlt oder ist kein Objekt", name);
    else
    {
        req_string(c, returns, "type", name, true);
        req_string(c, returns, "meaning", name, true);
    }
    errors = req_array(c, fn, "errors", name, false);
    for (i = 0; errors != NULL && i < errors->count; i++)
    {
        const JsonValue *e = errors->items[i];
        const char *code = req_string(c, e, "code", name, true);
        req_string(c, e, "when", name, true);
        if (code != NULL && !sl_contains(&c->status_codes, code))
            diag_error(&c->diag, c->file, line_of(e), "META-ERRCODE", "%s: unbekannter Statuscode %s", name, code);
    }

    /* Parameter */
    params = req_array(c, fn, "params", name, false);
    for (i = 0; params != NULL && i < params->count; i++)
    {
        const JsonValue *p = params->items[i];
        req_string(c, p, "name", name, true);
        req_string(c, p, "type", name, true);
        req_string(c, p, "description", name, true);
        check_enum_field(c, p, "direction", name, k_directions, false);
        check_enum_field(c, p, "ownership", name, k_ownership, true);
        v = json_get(p, "nullable");
        if (v != NULL && v->type != JSON_BOOL && v->type != JSON_STRING)
            diag_error(&c->diag, c->file, line_of(v), "META-SCHEMA",
                       "%s: \"nullable\" muss true/false oder eine Bedingung sein", name);
    }

    /* Signatur gegen params/returns */
    signature = req_string(c, fn, "signature", name, true);
    if (signature == NULL)
        return;
    if (!cparse_signature(signature, &sig, error, sizeof error))
    {
        diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE", "%s: %s", name, error);
        return;
    }
    if (strcmp(sig.name, name) != 0)
        diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE",
                   "%s: Signatur nennt die Funktion \"%s\"", name, sig.name);
    if (returns != NULL && json_get_string(returns, "type") != NULL)
    {
        char *rt = ctype_canonical(json_get_string(returns, "type"));
        if (strcmp(rt, sig.return_type) != 0)
            diag_error(&c->diag, c->file, line_of(returns), "META-SIGNATURE",
                       "%s: returns.type \"%s\" passt nicht zur Signatur (\"%s\")", name, rt, sig.return_type);
        free(rt);
    }
    if (params != NULL)
    {
        if (params->count != sig.param_count)
            diag_error(&c->diag, c->file, line_of(params), "META-SIGNATURE",
                       "%s: %zu Parameter in \"params\", %zu in der Signatur", name, params->count,
                       sig.param_count);
        for (i = 0; i < params->count && i < sig.param_count; i++)
        {
            const char *pn = json_get_string(params->items[i], "name");
            const char *pt = json_get_string(params->items[i], "type");
            if (pn != NULL && (sig.params[i].name == NULL || strcmp(pn, sig.params[i].name) != 0))
                diag_error(&c->diag, c->file, line_of(params->items[i]), "META-SIGNATURE",
                           "%s: Parameter %zu heisst \"%s\", in der Signatur \"%s\"", name, i + 1, pn,
                           sig.params[i].name != NULL ? sig.params[i].name : "(ohne Namen)");
            if (pt != NULL)
            {
                char *ct = ctype_canonical(pt);
                if (strcmp(ct, sig.params[i].type) != 0)
                    diag_error(&c->diag, c->file, line_of(params->items[i]), "META-SIGNATURE",
                               "%s: Parameter \"%s\" hat Typ \"%s\", in der Signatur \"%s\"", name,
                               pn != NULL ? pn : "?", ct, sig.params[i].type);
                free(ct);
            }
        }
    }
    cdecl_free(&sig);
}

/* ---- Header-Abgleich -------------------------------------------------------------- */

typedef struct FoundDecl
{
    CDecl decl;
    char *header; /* relativ zu include/ */
} FoundDecl;

static void compare_with_headers(Ctx *c, const StrList *headers)
{
    const JsonValue *functions = json_get(c->lib, "functions");
    FoundDecl *found = NULL;
    size_t found_count = 0;
    size_t i;
    size_t k;
    StrBuf macro;

    sb_init(&macro);
    if (c->opt->api_macro != NULL)
        sb_puts(&macro, c->opt->api_macro);
    else if (c->name != NULL)
    {
        sb_puts(&macro, "CLIB_");
        for (i = 0; c->name[i] != '\0'; i++)
            sb_putc(&macro, (char)toupper((unsigned char)c->name[i]));
        sb_puts(&macro, "_API");
    }
    if (macro.length == 0)
        return;

    for (i = 0; i < headers->count; i++)
    {
        char *rel = path_join("include", headers->items[i]);
        char *full = path_join(c->opt->root, rel);
        size_t length;
        char *text = read_file(full, &length);
        CDeclList list = {NULL, 0, 0};

        if (text == NULL)
        {
            diag_error(&c->diag, c->file, 0, "META-HEADERS", "Header %s kann nicht gelesen werden", rel);
        }
        else
        {
            cscan_declarations(text, rel, macro.data, &list, &c->diag);
            for (k = 0; k < list.count; k++)
            {
                size_t m;
                for (m = 0; m < found_count; m++)
                {
                    if (strcmp(found[m].decl.name, list.items[k].name) == 0)
                    {
                        diag_error(&c->diag, rel, list.items[k].line, "META-DUP",
                                   "%s ist auch in %s deklariert", list.items[k].name, found[m].header);
                    }
                }
                found = (FoundDecl *)xrealloc(found, (found_count + 1) * sizeof *found);
                found[found_count].decl = list.items[k];
                found[found_count].header = xstrdup(headers->items[i]);
                found_count++;
            }
            free(list.items); /* Elemente wurden uebernommen */
            free(text);
        }
        free(rel);
        free(full);
    }

    /* JSON -> Header */
    for (i = 0; functions != NULL && i < functions->count; i++)
    {
        const JsonValue *fn = functions->items[i];
        const char *name = json_get_string(fn, "name");
        const char *header = json_get_string(fn, "header");
        const char *signature = json_get_string(fn, "signature");
        FoundDecl *f = NULL;
        CDecl sig;
        char error[256];

        if (name == NULL)
            continue;
        for (k = 0; k < found_count; k++)
            if (strcmp(found[k].decl.name, name) == 0)
                f = &found[k];
        if (f == NULL)
        {
            diag_error(&c->diag, c->file, line_of(fn), "META-MISSING-IN-HEADER",
                       "%s steht in library.json, ist aber in keinem oeffentlichen Header mit %s deklariert",
                       name, macro.data);
            continue;
        }
        if (header != NULL && strcmp(header, f->header) != 0)
            diag_error(&c->diag, c->file, line_of(json_get(fn, "header")), "META-HEADERS",
                       "%s ist in %s deklariert, library.json nennt %s", name, f->header, header);
        if (signature == NULL || !cparse_signature(signature, &sig, error, sizeof error))
            continue;
        if (strcmp(sig.return_type, f->decl.return_type) != 0)
            diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE",
                       "%s: Rueckgabetyp im Header \"%s\", in library.json \"%s\"", name,
                       f->decl.return_type, sig.return_type);
        if (sig.variadic != f->decl.variadic)
            diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE",
                       "%s: variadisch im Header und in library.json verschieden", name);
        if (sig.param_count != f->decl.param_count)
        {
            diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE",
                       "%s: %zu Parameter im Header, %zu in library.json", name, f->decl.param_count,
                       sig.param_count);
        }
        else
        {
            for (k = 0; k < sig.param_count; k++)
            {
                const char *hn = f->decl.params[k].name;
                const char *jn = sig.params[k].name;
                if (hn == NULL)
                    diag_error(&c->diag, f->header, f->decl.line, "META-SIGNATURE",
                               "%s: Parameter %zu hat im Header keinen Namen", name, k + 1);
                else if (jn == NULL || strcmp(hn, jn) != 0)
                    diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE",
                               "%s: Parameter %zu heisst im Header \"%s\", in library.json \"%s\"", name,
                               k + 1, hn, jn != NULL ? jn : "(ohne Namen)");
                if (strcmp(f->decl.params[k].type, sig.params[k].type) != 0)
                    diag_error(&c->diag, c->file, line_of(json_get(fn, "signature")), "META-SIGNATURE",
                               "%s: Parameter %zu hat im Header Typ \"%s\", in library.json \"%s\"", name,
                               k + 1, f->decl.params[k].type, sig.params[k].type);
            }
        }
        cdecl_free(&sig);
    }

    /* Header -> JSON */
    for (k = 0; k < found_count; k++)
    {
        bool listed = false;
        for (i = 0; functions != NULL && i < functions->count; i++)
        {
            const char *name = json_get_string(functions->items[i], "name");
            if (name != NULL && strcmp(name, found[k].decl.name) == 0)
                listed = true;
        }
        if (!listed)
        {
            char *rel = path_join("include", found[k].header);
            diag_error(&c->diag, rel, found[k].decl.line, "META-MISSING-IN-JSON",
                       "%s ist oeffentlich deklariert, fehlt aber in library.json", found[k].decl.name);
            free(rel);
        }
        cdecl_free(&found[k].decl);
        free(found[k].header);
    }
    free(found);
    sb_free(&macro);
}

/* ---- Includes und rohe Speicheraufrufe --------------------------------------------- */

static char *module_of_include(const char *path)
{
    const char *rest;
    const char *slash;
    char *module;
    static const char *const suffixes[] = {"_version", "_export", "_legacy", NULL};
    size_t i;

    if (!str_starts_with(path, "clib/"))
        return NULL;
    rest = path + 5;
    slash = strchr(rest, '/');
    if (slash != NULL)
    {
        module = xstrndup(rest, (size_t)(slash - rest));
        if (strcmp(module, "ds") == 0)
        {
            free(module);
            module = xstrdup("data_structures");
        }
        return module;
    }
    if (!str_ends_with(rest, ".h"))
        return NULL;
    module = xstrndup(rest, strlen(rest) - 2);
    for (i = 0; suffixes[i] != NULL; i++)
    {
        if (str_ends_with(module, suffixes[i]))
        {
            module[strlen(module) - strlen(suffixes[i])] = '\0';
            break;
        }
    }
    return module;
}

static void check_sources(Ctx *c)
{
    StrList depends;
    StrList allowed;
    size_t i;
    size_t k;

    sl_init(&depends);
    sl_init(&allowed);
    string_array(c, json_get(c->lib, "depends"), "Bibliothek", "depends", &depends);
    normalize_list(&c->opt->raw_alloc_allowed, NULL, &allowed);
    for (i = 0; i < c->opt->scan_files.count; i++)
    {
        char *rel = path_normalize(c->opt->scan_files.items[i]);
        char *full = path_join(c->opt->root, rel);
        size_t length;
        char *text = read_file(full, &length);
        CInclude *includes = NULL;
        size_t count;

        if (text == NULL)
        {
            diag_error(&c->diag, rel, 0, "META-IO", "Datei kann nicht gelesen werden");
            free(rel);
            free(full);
            continue;
        }
        count = cscan_includes(text, &includes);
        for (k = 0; k < count; k++)
        {
            char *module = module_of_include(includes[k].path);
            if (module != NULL && c->name != NULL && strcmp(module, c->name) != 0 &&
                !sl_contains(&depends, module))
            {
                diag_error(&c->diag, rel, includes[k].line, "META-INCLUDE",
                           "bindet \"%s\" ein, aber \"%s\" steht nicht in depends", includes[k].path, module);
            }
            free(module);
            free(includes[k].path);
        }
        free(includes);
        if (!sl_contains(&allowed, rel))
            cscan_raw_allocations(text, rel, &c->diag);
        free(text);
        free(rel);
        free(full);
    }
    sl_free(&depends);
    sl_free(&allowed);
}

/* ---- Einstieg --------------------------------------------------------------------- */

int meta_check(const CheckOptions *options)
{
    Ctx c;
    StrList headers;
    StrList seen;
    StrList examples;
    const JsonValue *functions;
    size_t i;
    size_t type_count;

    memset(&c, 0, sizeof c);
    c.opt = options;
    c.file = options->library_json;
    sl_init(&c.status_codes);
    sl_init(&c.categories);
    sl_init(&c.known_functions);
    sl_init(&c.tech_debt_ids);
    sl_init(&headers);
    sl_init(&seen);
    sl_init(&examples);

    c.lib = meta_load_json(options->library_json, &c.diag);
    if (c.lib == NULL)
        return 1;
    if (c.lib->type != JSON_OBJECT)
    {
        diag_error(&c.diag, c.file, 1, "META-SCHEMA", "library.json muss ein Objekt sein");
        json_free(c.lib);
        return 1;
    }

    load_status_codes(&c);
    load_categories(&c);
    collect_function_names(c.lib, &c.known_functions);
    for (i = 0; i < options->with_jsons.count; i++)
    {
        JsonValue *other = meta_load_json(options->with_jsons.items[i], &c.diag);
        if (other != NULL)
        {
            collect_function_names(other, &c.known_functions);
            json_free(other);
        }
    }
    normalize_list(&options->expect_examples, NULL, &examples);

    check_library_fields(&c, &headers);
    check_types(&c, &headers);
    functions = req_array(&c, c.lib, "functions", "Bibliothek", false);
    for (i = 0; functions != NULL && i < functions->count; i++)
    {
        if (functions->items[i]->type != JSON_OBJECT)
        {
            diag_error(&c.diag, c.file, line_of(functions->items[i]), "META-SCHEMA",
                       "Eintrag in \"functions\" ist kein Objekt");
            continue;
        }
        check_function(&c, functions->items[i], &headers, &seen, &examples);
    }
    compare_with_headers(&c, &headers);
    check_sources(&c);

    type_count = json_get(c.lib, "types") != NULL ? json_get(c.lib, "types")->count : 0;
    printf("clib_meta check %s: %zu Funktionen, %zu Typen, %zu Fehler\n",
           c.name != NULL ? c.name : "?", seen.count, type_count, c.diag.errors);

    sl_free(&headers);
    sl_free(&seen);
    sl_free(&examples);
    sl_free(&c.status_codes);
    sl_free(&c.categories);
    sl_free(&c.known_functions);
    sl_free(&c.tech_debt_ids);
    json_free(c.lib);
    return c.diag.errors == 0 ? 0 : 1;
}
