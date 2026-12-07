/* clib_meta gen-check, registry und skeleton. */
#include <stdlib.h>
#include <string.h>

#include "cscan.h"
#include "meta.h"

/* "type name" mit dem Namen vor einer Array-Klammer: "int []" + "a" -> "int a[]" */
static char *param_text(const char *type, const char *name)
{
    StrBuf b;
    const char *bracket = strchr(type, '[');
    size_t n;

    sb_init(&b);
    if (name == NULL || name[0] == '\0')
    {
        sb_puts(&b, type);
        return sb_take(&b);
    }
    if (bracket != NULL)
    {
        n = (size_t)(bracket - type);
        while (n > 0 && type[n - 1] == ' ')
            n--;
        sb_putn(&b, type, n);
        sb_printf(&b, " %s", name);
        for (; *bracket != '\0'; bracket++)
            if (*bracket != ' ')
                sb_putc(&b, *bracket);
        return sb_take(&b);
    }
    n = strlen(type);
    sb_puts(&b, type);
    if (n == 0 || type[n - 1] != '*')
        sb_putc(&b, ' ');
    sb_puts(&b, name);
    return sb_take(&b);
}

/* ---- gen-check ------------------------------------------------------------------ */

static void write_c_string_literal(FILE *out, const char *text)
{
    fputc('"', out);
    for (; *text != '\0'; text++)
    {
        if (*text == '"' || *text == '\\')
            fputc('\\', out);
        fputc(*text, out);
    }
    fputc('"', out);
}

int meta_gen_check(const char *library_json, const char *output_c)
{
    Diag diag = {0, 0};
    JsonValue *lib = meta_load_json(library_json, &diag);
    const JsonValue *headers;
    const JsonValue *functions;
    const JsonValue *types;
    const char *name;
    FILE *out;
    size_t i;
    size_t k;
    size_t fn_count = 0;
    size_t type_checks = 0;

    if (lib == NULL)
        return 1;
    name = json_get_string(lib, "library");
    headers = json_get(lib, "headers");
    functions = json_get(lib, "functions");
    types = json_get(lib, "types");
    if (name == NULL || headers == NULL || functions == NULL)
    {
        diag_error(&diag, library_json, 0, "META-SCHEMA", "library, headers oder functions fehlt");
        json_free(lib);
        return 1;
    }

    out = fopen(output_c, "wb");
    if (out == NULL)
    {
        diag_error(&diag, output_c, 0, "META-IO", "Datei kann nicht geschrieben werden");
        json_free(lib);
        return 2;
    }

    fprintf(out, "/*\n * Erzeugt von clib_meta %s aus library.json der Bibliothek \"%s\".\n", CLIB_META_VERSION, name);
    fputs(" * Nicht bearbeiten. Der Compiler prueft hier jede Signatur, jeden Enum-Wert und\n"
          " * jedes Strukturfeld aus library.json gegen die echten Header; der Linker prueft,\n"
          " * dass jede Funktion implementiert ist.\n */\n", out);
    fputs("#include <stdio.h>\n\n", out);
    for (i = 0; i < headers->count; i++)
    {
        if (headers->items[i]->type == JSON_STRING)
            fprintf(out, "#include \"%s\"\n", headers->items[i]->text);
    }
    fputs("\n#define CLIB_META_EXPECT_FUNCTION(fn, type) \\\n"
          "    _Static_assert(_Generic(&(fn), type: 1, default: 0), \\\n"
          "                   \"clib_meta: Signatur von \" #fn \" weicht von library.json ab\")\n\n",
          out);

    /* Signaturen */
    for (i = 0; i < functions->count; i++)
    {
        const char *signature = json_get_string(functions->items[i], "signature");
        CDecl sig;
        char error[256];

        if (signature == NULL || !cparse_signature(signature, &sig, error, sizeof error))
        {
            diag_error(&diag, library_json, functions->items[i]->line, "META-SIGNATURE",
                       "Signatur nicht lesbar: %s", signature != NULL ? error : "fehlt");
            continue;
        }
        fprintf(out, "CLIB_META_EXPECT_FUNCTION(%s, %s (*)(", sig.name, sig.return_type);
        if (sig.param_count == 0 && !sig.variadic)
            fputs("void", out);
        for (k = 0; k < sig.param_count; k++)
            fprintf(out, "%s%s", k > 0 ? ", " : "", sig.params[k].type);
        if (sig.variadic)
            fputs(sig.param_count > 0 ? ", ..." : "...", out);
        fputs("));\n", out);
        fn_count++;
        cdecl_free(&sig);
    }

    /* Typen */
    for (i = 0; types != NULL && i < types->count; i++)
    {
        const JsonValue *t = types->items[i];
        const char *tname = json_get_string(t, "name");
        const char *kind = json_get_string(t, "kind");
        if (tname == NULL || kind == NULL)
            continue;
        fprintf(out, "\n/* Typ %s (%s) */\n", tname, kind);
        if (strcmp(kind, "enum") == 0)
        {
            const JsonValue *values = json_get(t, "values");
            fprintf(out, "_Static_assert(sizeof(%s) > 0, \"clib_meta: Typ %s fehlt\");\n", tname, tname);
            for (k = 0; values != NULL && k < values->count; k++)
            {
                const char *vn = json_get_string(values->items[k], "name");
                const JsonValue *vv = json_get(values->items[k], "value");
                if (vn == NULL || vv == NULL || vv->text == NULL)
                    continue;
                fprintf(out, "_Static_assert((long long)(%s) == %sLL, ", vn, vv->text);
                {
                    StrBuf msg;
                    sb_init(&msg);
                    sb_printf(&msg, "clib_meta: %s hat nicht den Wert %s", vn, vv->text);
                    write_c_string_literal(out, msg.data);
                    sb_free(&msg);
                }
                fputs(");\n", out);
                type_checks++;
            }
        }
        else if (strcmp(kind, "struct") == 0)
        {
            const JsonValue *fields = json_get(t, "fields");
            fprintf(out, "extern %s clib_meta_object_%zu; /* nur fuer Typpruefungen, nie definiert */\n", tname, i);
            for (k = 0; fields != NULL && k < fields->count; k++)
            {
                const char *fname = json_get_string(fields->items[k], "name");
                const char *ftype = json_get_string(fields->items[k], "type");
                if (fname == NULL || ftype == NULL)
                    continue;
                fprintf(out, "_Static_assert(_Generic(clib_meta_object_%zu.%s, %s: 1, default: 0), ", i, fname, ftype);
                {
                    StrBuf msg;
                    sb_init(&msg);
                    sb_printf(&msg, "clib_meta: Feld %s.%s fehlt oder hat einen anderen Typ", tname, fname);
                    write_c_string_literal(out, msg.data);
                    sb_free(&msg);
                }
                fputs(");\n", out);
                type_checks++;
            }
        }
        else
        {
            fprintf(out, "_Static_assert(sizeof(%s *) > 0, \"clib_meta: Typ %s fehlt\");\n", tname, tname);
            type_checks++;
        }
    }

    /* Linker-Pruefung: jede Funktion muss eine Definition haben. */
    fputs("\ntypedef void (*clib_meta_function)(void);\n\nint main(void)\n{\n", out);
    /* volatile: der Optimierer darf die Verweise nicht entfernen, sonst muesste der
       Linker fehlende Implementierungen in Release-Builds gar nicht aufloesen. */
    fprintf(out, "    volatile clib_meta_function functions[%zu];\n    size_t count = 0;\n    size_t i;\n\n",
            fn_count > 0 ? fn_count : 1);
    for (i = 0; i < functions->count; i++)
    {
        const char *fname = json_get_string(functions->items[i], "name");
        if (fname != NULL)
            fprintf(out, "    functions[count++] = (clib_meta_function)%s;\n", fname);
    }
    fputs("\n    for (i = 0; i < count; i++)\n    {\n        if (functions[i] == NULL)\n"
          "        {\n            return 1;\n        }\n    }\n", out);
    fprintf(out, "    printf(\"clib_meta: %s - %%zu Funktionen und %zu Typpruefungen bestaetigt\\n\", count);\n",
            name, type_checks);
    fputs("    return 0;\n}\n", out);

    if (fclose(out) != 0)
    {
        diag_error(&diag, output_c, 0, "META-IO", "Schreiben fehlgeschlagen");
    }
    json_free(lib);
    return diag.errors == 0 ? 0 : 1;
}

/* ---- registry ------------------------------------------------------------------- */

static JsonValue *string_array_with_prefix(const JsonValue *array, const char *prefix)
{
    JsonValue *out = json_new(JSON_ARRAY);
    size_t i;
    for (i = 0; array != NULL && i < array->count; i++)
    {
        if (array->items[i]->type != JSON_STRING)
            continue;
        if (prefix != NULL && prefix[0] != '\0')
        {
            char *p = path_join(prefix, array->items[i]->text);
            json_append(out, json_new_string(p));
            free(p);
        }
        else
        {
            json_append(out, json_new_string(array->items[i]->text));
        }
    }
    return out;
}

static void copy_field(JsonValue *to, const JsonValue *from, const char *key)
{
    const JsonValue *v = json_get(from, key);
    if (v != NULL)
        json_set(to, key, json_clone(v));
}

static JsonValue *v1_function(const JsonValue *fn)
{
    JsonValue *out = json_new(JSON_OBJECT);
    JsonValue *params = json_new(JSON_ARRAY);
    JsonValue *notes = json_new(JSON_ARRAY);
    JsonValue *deps = json_new(JSON_ARRAY);
    const JsonValue *returns = json_get(fn, "returns");
    const JsonValue *v;
    const JsonValue *lifecycle = json_get(fn, "lifecycle");
    size_t i;
    StrBuf b;

    copy_field(out, fn, "name");
    json_set(out, "return_type", json_new_string(json_get_string(returns, "type")));
    v = json_get(fn, "params");
    for (i = 0; v != NULL && i < v->count; i++)
    {
        char *text = param_text(json_get_string(v->items[i], "type") != NULL ? json_get_string(v->items[i], "type") : "",
                                json_get_string(v->items[i], "name"));
        json_append(params, json_new_string(text));
        free(text);
    }
    json_set(out, "parameters", params);
    copy_field(out, fn, "description");
    copy_field(out, fn, "tags");
    copy_field(out, fn, "aliases");

    v = json_get(fn, "preconditions");
    for (i = 0; v != NULL && i < v->count; i++)
        json_append(notes, json_clone(v->items[i]));
    v = json_get(fn, "postconditions");
    for (i = 0; v != NULL && i < v->count; i++)
        json_append(notes, json_clone(v->items[i]));
    v = json_get(fn, "use_when");
    for (i = 0; v != NULL && i < v->count; i++)
    {
        sb_init(&b);
        sb_printf(&b, "Verwenden, wenn: %s", v->items[i]->text != NULL ? v->items[i]->text : "");
        json_append(notes, json_new_string(b.data));
        sb_free(&b);
    }
    v = json_get(fn, "avoid_when");
    for (i = 0; v != NULL && i < v->count; i++)
    {
        sb_init(&b);
        sb_printf(&b, "Nicht verwenden, wenn: %s", v->items[i]->text != NULL ? v->items[i]->text : "");
        json_append(notes, json_new_string(b.data));
        sb_free(&b);
    }
    v = json_get(fn, "errors");
    for (i = 0; v != NULL && i < v->count; i++)
    {
        sb_init(&b);
        sb_printf(&b, "Fehler %s: %s", json_get_string(v->items[i], "code") != NULL ? json_get_string(v->items[i], "code") : "?",
                  json_get_string(v->items[i], "when") != NULL ? json_get_string(v->items[i], "when") : "");
        json_append(notes, json_new_string(b.data));
        sb_free(&b);
    }
    json_set(out, "usage_notes", notes);

    v = lifecycle != NULL ? json_get(lifecycle, "requires") : NULL;
    for (i = 0; v != NULL && i < v->count; i++)
        json_append(deps, json_clone(v->items[i]));
    json_set(out, "dependencies", deps);
    return out;
}

static int write_json_file(const char *path, const JsonValue *value, Diag *diag)
{
    FILE *out = fopen(path, "wb");
    if (out == NULL)
    {
        diag_error(diag, path, 0, "META-IO", "Datei kann nicht geschrieben werden");
        return 2;
    }
    json_write(out, value);
    if (fclose(out) != 0)
    {
        diag_error(diag, path, 0, "META-IO", "Schreiben fehlgeschlagen");
        return 2;
    }
    return 0;
}

int meta_registry(const RegistryOptions *options)
{
    Diag diag = {0, 0};
    size_t n = options->library_jsons.count;
    JsonValue **libs;
    const char **names;
    size_t *order;
    bool *placed;
    size_t placed_count = 0;
    JsonValue *root;
    JsonValue *libraries;
    JsonValue *functions;
    JsonValue *types;
    JsonValue *dep_order;
    size_t i;
    size_t k;
    size_t m;
    size_t fn_total = 0;
    int rc = 0;

    if (n == 0 || n != options->source_dirs.count || options->output == NULL)
    {
        fputs("clib_meta registry: --library <json> <ordner> und --output sind Pflicht\n", stderr);
        return 2;
    }
    libs = (JsonValue **)xcalloc(n, sizeof *libs);
    names = (const char **)xcalloc(n, sizeof *names);
    order = (size_t *)xcalloc(n, sizeof *order);
    placed = (bool *)xcalloc(n, sizeof *placed);

    for (i = 0; i < n; i++)
    {
        libs[i] = meta_load_json(options->library_jsons.items[i], &diag);
        names[i] = libs[i] != NULL ? json_get_string(libs[i], "library") : NULL;
        if (libs[i] != NULL && names[i] == NULL)
            diag_error(&diag, options->library_jsons.items[i], 0, "META-SCHEMA", "\"library\" fehlt");
        for (k = 0; k < i; k++)
            if (names[i] != NULL && names[k] != NULL && strcmp(names[i], names[k]) == 0)
                diag_error(&diag, options->library_jsons.items[i], 0, "META-DUP", "Bibliothek %s doppelt", names[i]);
    }
    if (diag.errors > 0)
    {
        rc = 1;
        goto done;
    }

    /* Abhaengigkeiten pruefen und topologisch ordnen (stabil in Eingabereihenfolge). */
    for (i = 0; i < n; i++)
    {
        const JsonValue *deps = json_get(libs[i], "depends");
        for (k = 0; deps != NULL && k < deps->count; k++)
        {
            bool known = false;
            for (m = 0; m < n; m++)
                if (deps->items[k]->type == JSON_STRING && strcmp(deps->items[k]->text, names[m]) == 0)
                    known = true;
            if (!known)
                diag_error(&diag, options->library_jsons.items[i], deps->items[k]->line, "META-DEPENDS",
                           "%s haengt von \"%s\" ab, das nicht in der Registry ist", names[i],
                           deps->items[k]->text != NULL ? deps->items[k]->text : "?");
        }
    }
    while (placed_count < n && diag.errors == 0)
    {
        bool progress = false;
        for (i = 0; i < n; i++)
        {
            const JsonValue *deps = json_get(libs[i], "depends");
            bool ready = true;
            if (placed[i])
                continue;
            for (k = 0; deps != NULL && k < deps->count; k++)
            {
                for (m = 0; m < n; m++)
                    if (strcmp(deps->items[k]->text, names[m]) == 0 && !placed[m])
                        ready = false;
            }
            if (ready)
            {
                placed[i] = true;
                order[placed_count++] = i;
                progress = true;
                break;
            }
        }
        if (!progress)
        {
            StrBuf b;
            sb_init(&b);
            for (i = 0; i < n; i++)
                if (!placed[i])
                    sb_printf(&b, "%s%s", b.length > 0 ? ", " : "", names[i]);
            diag_error(&diag, options->output, 0, "META-CYCLE", "zyklische Abhaengigkeit zwischen: %s", b.data);
            sb_free(&b);
        }
    }
    if (diag.errors > 0)
    {
        rc = 1;
        goto done;
    }

    root = json_new(JSON_OBJECT);
    json_set(root, "schema_version", json_new_int(2));
    json_set(root, "kind", json_new_string("clib-registry"));
    json_set(root, "generator", json_new_string("clib_meta " CLIB_META_VERSION));
    json_set(root, "clib_version", json_new_string(options->clib_version != NULL ? options->clib_version : ""));
    dep_order = json_new(JSON_ARRAY);
    libraries = json_new(JSON_ARRAY);
    types = json_new(JSON_ARRAY);
    functions = json_new(JSON_ARRAY);

    for (m = 0; m < n; m++)
    {
        const JsonValue *lib;
        const char *dir;
        JsonValue *entry = json_new(JSON_OBJECT);
        const JsonValue *fns;
        const JsonValue *tys;
        char *example;

        i = order[m];
        lib = libs[i];
        dir = options->source_dirs.items[i];
        json_append(dep_order, json_new_string(names[i]));

        json_set(entry, "library", json_new_string(names[i]));
        copy_field(entry, lib, "version");
        copy_field(entry, lib, "description");
        copy_field(entry, lib, "include");
        copy_field(entry, lib, "headers");
        copy_field(entry, lib, "generated_headers");
        json_set(entry, "source_dir", json_new_string(dir));
        json_set(entry, "sources", string_array_with_prefix(json_get(lib, "sources"), dir));
        copy_field(entry, lib, "cmake_target");
        copy_field(entry, lib, "depends");
        copy_field(entry, lib, "system_libs");
        copy_field(entry, lib, "categories");
        copy_field(entry, lib, "prefixes");
        fns = json_get(lib, "functions");
        tys = json_get(lib, "types");
        json_set(entry, "function_count", json_new_int(fns != NULL ? (long long)fns->count : 0));
        json_set(entry, "type_count", json_new_int(tys != NULL ? (long long)tys->count : 0));
        json_append(libraries, entry);

        for (k = 0; tys != NULL && k < tys->count; k++)
        {
            JsonValue *t = json_new(JSON_OBJECT);
            size_t f;
            json_set(t, "library", json_new_string(names[i]));
            for (f = 0; f < tys->items[k]->count; f++)
                json_set(t, tys->items[k]->keys[f], json_clone(tys->items[k]->items[f]));
            json_append(types, t);
        }
        for (k = 0; fns != NULL && k < fns->count; k++)
        {
            JsonValue *fn = json_new(JSON_OBJECT);
            const char *fname = json_get_string(fns->items[k], "name");
            StrBuf q;
            size_t f;

            sb_init(&q);
            sb_printf(&q, "%s::%s", names[i], fname != NULL ? fname : "?");
            json_set(fn, "qualified_name", json_new_string(q.data));
            sb_free(&q);
            json_set(fn, "library", json_new_string(names[i]));
            for (f = 0; f < fns->items[k]->count; f++)
            {
                const char *key = fns->items[k]->keys[f];
                if (strcmp(key, "example") == 0 && fns->items[k]->items[f]->type == JSON_STRING)
                {
                    example = path_join(dir, fns->items[k]->items[f]->text);
                    json_set(fn, key, json_new_string(example));
                    free(example);
                }
                else
                {
                    json_set(fn, key, json_clone(fns->items[k]->items[f]));
                }
            }
            json_append(functions, fn);
            fn_total++;
        }

        if (options->v1_dir != NULL)
        {
            JsonValue *v1 = json_new(JSON_OBJECT);
            JsonValue *v1_fns = json_new(JSON_ARRAY);
            JsonValue *v1_notes = json_new(JSON_ARRAY);
            JsonValue *srcs = string_array_with_prefix(json_get(lib, "sources"), dir);
            StrBuf path;
            StrBuf note;

            json_set(v1, "schema_version", json_new_int(1));
            json_set(v1, "library", json_new_string(names[i]));
            json_set(v1, "header", json_new_string(json_get_string(lib, "include")));
            json_set(v1, "source", json_new_string(srcs->count > 0 ? srcs->items[0]->text : ""));
            json_set(v1, "sources", srcs);
            json_set(v1, "language", json_new_string("C"));
            copy_field(v1, lib, "description");
            json_set(v1, "function_count", json_new_int(fns != NULL ? (long long)fns->count : 0));
            sb_init(&note);
            {
                /* Fuer Schema v2 bleibt der Text exakt wie bisher (v1-Ausgabe byte-gleich). */
                const JsonValue *sv = json_get(lib, "schema_version");
                int schema = (sv != NULL && json_is_integer(sv) && sv->number == 3.0) ? 3 : 2;
                sb_printf(&note, "Erzeugt von clib_meta %s aus %s/library.json (Schema v%d).", CLIB_META_VERSION,
                          dir, schema);
            }
            json_append(v1_notes, json_new_string(note.data));
            sb_free(&note);
            json_set(v1, "integration_notes", v1_notes);
            for (k = 0; fns != NULL && k < fns->count; k++)
                json_append(v1_fns, v1_function(fns->items[k]));
            json_set(v1, "functions", v1_fns);

            sb_init(&path);
            sb_printf(&path, "%s/%s_registry.json", options->v1_dir, names[i]);
            if (write_json_file(path.data, v1, &diag) != 0)
                rc = 2;
            sb_free(&path);
            json_free(v1);
        }
    }

    json_set(root, "dependency_order", dep_order);
    json_set(root, "libraries", libraries);
    json_set(root, "types", types);
    json_set(root, "functions", functions);
    if (write_json_file(options->output, root, &diag) != 0)
        rc = 2;
    printf("clib_meta registry: %zu Bibliotheken, %zu Funktionen, %zu Typen -> %s\n", n, fn_total,
           types->count, options->output);
    json_free(root);

done:
    for (i = 0; i < n; i++)
        json_free(libs[i]);
    free(libs);
    free(names);
    free(order);
    free(placed);
    return rc;
}

/* ---- skeleton ------------------------------------------------------------------- */

static JsonValue *string_list(const char *const *items)
{
    JsonValue *a = json_new(JSON_ARRAY);
    for (; *items != NULL; items++)
        json_append(a, json_new_string(*items));
    return a;
}

int meta_skeleton(const char *header, const char *api_macro, const char *header_name)
{
    static const char *const none[] = {"none", NULL};
    static const char *const empty[] = {NULL};
    Diag diag = {0, 0};
    size_t length;
    char *text = read_file(header, &length);
    CDeclList list = {NULL, 0, 0};
    JsonValue *out;
    size_t i;
    size_t k;

    if (text == NULL)
    {
        diag_error(&diag, header, 0, "META-IO", "Header kann nicht gelesen werden");
        return 2;
    }
    cscan_declarations(text, header, api_macro, &list, &diag);
    out = json_new(JSON_ARRAY);
    for (i = 0; i < list.count; i++)
    {
        const CDecl *d = &list.items[i];
        JsonValue *fn = json_new(JSON_OBJECT);
        JsonValue *params = json_new(JSON_ARRAY);
        JsonValue *returns = json_new(JSON_OBJECT);
        StrBuf sig;
        char *brief = cdoc_brief(d->doc);

        sb_init(&sig);
        sb_printf(&sig, "%s %s(", d->return_type, d->name);
        for (k = 0; k < d->param_count; k++)
        {
            char *pt = param_text(d->params[k].type, d->params[k].name);
            sb_printf(&sig, "%s%s", k > 0 ? ", " : "", pt);
            free(pt);
        }
        if (d->param_count == 0)
            sb_puts(&sig, "void");
        sb_puts(&sig, ")");

        json_set(fn, "name", json_new_string(d->name));
        json_set(fn, "signature", json_new_string(sig.data));
        json_set(fn, "header", json_new_string(header_name != NULL ? header_name : header));
        json_set(fn, "description", json_new_string(brief != NULL ? brief : "TODO"));
        json_set(fn, "category", json_new_string("TODO"));
        for (k = 0; k < d->param_count; k++)
        {
            JsonValue *p = json_new(JSON_OBJECT);
            const char *pn = d->params[k].name != NULL ? d->params[k].name : "";
            const char *pt = d->params[k].type;
            char *pdoc = cdoc_param(d->doc, pn);
            const char *direction = "in";
            if (str_starts_with(pn, "out_"))
                direction = "out";
            else if (str_starts_with(pn, "in_out_"))
                direction = "inout";
            else if (strchr(pt, '*') != NULL && !str_starts_with(pt, "const"))
                direction = "inout";
            json_set(p, "name", json_new_string(pn));
            json_set(p, "type", json_new_string(pt));
            json_set(p, "direction", json_new_string(direction));
            json_set(p, "nullable", json_new_bool(false));
            json_set(p, "description", json_new_string(pdoc != NULL ? pdoc : "TODO"));
            json_append(params, p);
            free(pdoc);
        }
        json_set(fn, "params", params);
        json_set(returns, "type", json_new_string(d->return_type));
        json_set(returns, "meaning", json_new_string("TODO"));
        json_set(fn, "returns", returns);
        json_set(fn, "errors", json_new(JSON_ARRAY));
        json_set(fn, "side_effects", string_list(none));
        json_set(fn, "thread_safety", json_new_string("reentrant"));
        json_set(fn, "stability", json_new_string("experimental"));
        json_set(fn, "since", json_new_string("0.1.0"));
        json_set(fn, "tags", string_list(empty));
        json_set(fn, "aliases", string_list(empty));
        json_set(fn, "example", json_new_string("examples/TODO.c"));
        json_append(out, fn);
        sb_free(&sig);
        free(brief);
    }
    json_write(stdout, out);
    json_free(out);
    cdecl_list_free(&list);
    free(text);
    return diag.errors == 0 ? 0 : 1;
}
