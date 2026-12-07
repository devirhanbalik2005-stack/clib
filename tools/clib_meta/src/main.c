/*
 * clib_meta: Metadaten-Werkzeug fuer clib (reines C11, keine Abhaengigkeiten).
 *
 *   clib_meta check     --library <json> --root <ordner> --categories <json> [...]
 *   clib_meta gen-check --library <json> --output <datei.c>
 *   clib_meta registry  --library <json> <ordner> [...] --output <json> [--v1-dir <ordner>]
 *   clib_meta skeleton  --header <datei> --api-macro <MAKRO> [--header-name <clib/x.h>]
 *
 * Exit-Codes: 0 in Ordnung, 1 Befund, 2 Bedienfehler.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "meta.h"

static void usage(void)
{
    fputs("clib_meta " CLIB_META_VERSION " - Metadaten-Werkzeug fuer clib\n\n"
          "  clib_meta check --library <library.json> --root <ordner> --categories <json>\n"
          "                  [--core <core library.json>] [--name <modul>] [--version <x.y.z>]\n"
          "                  [--api-macro <MAKRO>] [--depend <modul>]... [--source <datei>]...\n"
          "                  [--example <datei>]... [--public-header <datei>]...\n"
          "                  [--scan <datei>]... [--allow-raw-alloc <datei>]... [--with <json>]...\n"
          "                  [--test <ctest-name>]... [--tech-debt <TECH_DEBT.md>]\n"
          "  clib_meta gen-check --library <library.json> --output <datei.c>\n"
          "  clib_meta registry --library <library.json> <ordner> [...] --output <json>\n"
          "                     [--v1-dir <ordner>] [--clib-version <x.y.z>]\n"
          "  clib_meta skeleton --header <datei> --api-macro <MAKRO> [--header-name <clib/x.h>]\n"
          "  clib_meta --version\n",
          stderr);
}

static const char *need(int argc, char **argv, int *i)
{
    if (*i + 1 >= argc)
    {
        fprintf(stderr, "clib_meta: Wert fuer %s fehlt\n", argv[*i]);
        exit(2);
    }
    *i += 1;
    return argv[*i];
}

static int cmd_check(int argc, char **argv)
{
    CheckOptions o;
    int i;
    int rc;

    memset(&o, 0, sizeof o);
    sl_init(&o.expect_depends);
    sl_init(&o.expect_sources);
    sl_init(&o.expect_examples);
    sl_init(&o.public_headers);
    sl_init(&o.scan_files);
    sl_init(&o.raw_alloc_allowed);
    sl_init(&o.with_jsons);
    sl_init(&o.known_tests);
    for (i = 2; i < argc; i++)
    {
        const char *a = argv[i];
        if (strcmp(a, "--library") == 0) o.library_json = need(argc, argv, &i);
        else if (strcmp(a, "--root") == 0) o.root = need(argc, argv, &i);
        else if (strcmp(a, "--core") == 0) o.core_json = need(argc, argv, &i);
        else if (strcmp(a, "--categories") == 0) o.categories_json = need(argc, argv, &i);
        else if (strcmp(a, "--name") == 0) o.expect_name = need(argc, argv, &i);
        else if (strcmp(a, "--version") == 0) o.expect_version = need(argc, argv, &i);
        else if (strcmp(a, "--api-macro") == 0) o.api_macro = need(argc, argv, &i);
        else if (strcmp(a, "--depend") == 0) sl_add(&o.expect_depends, need(argc, argv, &i));
        else if (strcmp(a, "--source") == 0) sl_add(&o.expect_sources, need(argc, argv, &i));
        else if (strcmp(a, "--example") == 0) sl_add(&o.expect_examples, need(argc, argv, &i));
        else if (strcmp(a, "--public-header") == 0) sl_add(&o.public_headers, need(argc, argv, &i));
        else if (strcmp(a, "--scan") == 0) sl_add(&o.scan_files, need(argc, argv, &i));
        else if (strcmp(a, "--allow-raw-alloc") == 0) sl_add(&o.raw_alloc_allowed, need(argc, argv, &i));
        else if (strcmp(a, "--with") == 0) sl_add(&o.with_jsons, need(argc, argv, &i));
        else if (strcmp(a, "--test") == 0) sl_add(&o.known_tests, need(argc, argv, &i));
        else if (strcmp(a, "--tech-debt") == 0) o.tech_debt = need(argc, argv, &i);
        else
        {
            fprintf(stderr, "clib_meta check: unbekannte Option %s\n", a);
            return 2;
        }
    }
    if (o.library_json == NULL || o.root == NULL || o.categories_json == NULL)
    {
        usage();
        return 2;
    }
    rc = meta_check(&o);
    sl_free(&o.expect_depends);
    sl_free(&o.expect_sources);
    sl_free(&o.expect_examples);
    sl_free(&o.public_headers);
    sl_free(&o.scan_files);
    sl_free(&o.raw_alloc_allowed);
    sl_free(&o.with_jsons);
    sl_free(&o.known_tests);
    return rc;
}

static int cmd_gen_check(int argc, char **argv)
{
    const char *library = NULL;
    const char *output = NULL;
    int i;

    for (i = 2; i < argc; i++)
    {
        if (strcmp(argv[i], "--library") == 0) library = need(argc, argv, &i);
        else if (strcmp(argv[i], "--output") == 0) output = need(argc, argv, &i);
        else
        {
            fprintf(stderr, "clib_meta gen-check: unbekannte Option %s\n", argv[i]);
            return 2;
        }
    }
    if (library == NULL || output == NULL)
    {
        usage();
        return 2;
    }
    return meta_gen_check(library, output);
}

static int cmd_registry(int argc, char **argv)
{
    RegistryOptions o;
    int i;
    int rc;

    memset(&o, 0, sizeof o);
    sl_init(&o.library_jsons);
    sl_init(&o.source_dirs);
    for (i = 2; i < argc; i++)
    {
        if (strcmp(argv[i], "--library") == 0)
        {
            sl_add(&o.library_jsons, need(argc, argv, &i));
            sl_add(&o.source_dirs, need(argc, argv, &i));
        }
        else if (strcmp(argv[i], "--output") == 0) o.output = need(argc, argv, &i);
        else if (strcmp(argv[i], "--v1-dir") == 0) o.v1_dir = need(argc, argv, &i);
        else if (strcmp(argv[i], "--clib-version") == 0) o.clib_version = need(argc, argv, &i);
        else
        {
            fprintf(stderr, "clib_meta registry: unbekannte Option %s\n", argv[i]);
            return 2;
        }
    }
    rc = meta_registry(&o);
    sl_free(&o.library_jsons);
    sl_free(&o.source_dirs);
    return rc;
}

static int cmd_skeleton(int argc, char **argv)
{
    const char *header = NULL;
    const char *macro = NULL;
    const char *name = NULL;
    int i;

    for (i = 2; i < argc; i++)
    {
        if (strcmp(argv[i], "--header") == 0) header = need(argc, argv, &i);
        else if (strcmp(argv[i], "--api-macro") == 0) macro = need(argc, argv, &i);
        else if (strcmp(argv[i], "--header-name") == 0) name = need(argc, argv, &i);
        else
        {
            fprintf(stderr, "clib_meta skeleton: unbekannte Option %s\n", argv[i]);
            return 2;
        }
    }
    if (header == NULL || macro == NULL)
    {
        usage();
        return 2;
    }
    return meta_skeleton(header, macro, name);
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        usage();
        return 2;
    }
    if (strcmp(argv[1], "check") == 0)
        return cmd_check(argc, argv);
    if (strcmp(argv[1], "gen-check") == 0)
        return cmd_gen_check(argc, argv);
    if (strcmp(argv[1], "registry") == 0)
        return cmd_registry(argc, argv);
    if (strcmp(argv[1], "skeleton") == 0)
        return cmd_skeleton(argc, argv);
    if (strcmp(argv[1], "--version") == 0)
    {
        puts("clib_meta " CLIB_META_VERSION);
        return 0;
    }
    usage();
    return 2;
}
