#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "clib_test.h"
#include "json.h"
#include "meta.h"
#include "util.h"

static JsonValue *load(const char *path)
{
    char error[256];
    size_t length;
    char *text = read_file(path, &length);
    JsonValue *v = text != NULL ? json_parse(text, length, error, sizeof error) : NULL;
    free(text);
    return v;
}

static const JsonValue *find_function(const JsonValue *registry, const char *qualified)
{
    const JsonValue *functions = json_get(registry, "functions");
    size_t i;
    for (i = 0; functions != NULL && i < functions->count; i++)
    {
        const char *q = json_get_string(functions->items[i], "qualified_name");
        if (q != NULL && strcmp(q, qualified) == 0)
            return functions->items[i];
    }
    return NULL;
}

CLIB_TEST(registry_orders_merges_and_exports_v1)
{
    RegistryOptions o;
    char output[1024];
    char v1_path[1024];
    JsonValue *reg;
    JsonValue *v1;
    const JsonValue *fn;
    const JsonValue *order;

    memset(&o, 0, sizeof o);
    sl_init(&o.library_jsons);
    sl_init(&o.source_dirs);
    /* absichtlich in falscher Reihenfolge: fixture vor core */
    sl_add(&o.library_jsons, META_TEST_FIXTURES "/good/library.json");
    sl_add(&o.source_dirs, "tools/fixture");
    sl_add(&o.library_jsons, META_TEST_CORE_JSON);
    sl_add(&o.source_dirs, "libs/core");
    snprintf(output, sizeof output, "%s/unit_registry.json", META_TEST_OUT);
    o.output = output;
    o.v1_dir = META_TEST_OUT;
    o.clib_version = "1.2.3";

    CLIB_ASSERT_EQ_INT(meta_registry(&o), 0);
    sl_free(&o.library_jsons);
    sl_free(&o.source_dirs);

    reg = load(output);
    CLIB_ASSERT_NOT_NULL(reg);
    CLIB_EXPECT_EQ_STR(json_get_string(reg, "kind"), "clib-registry");
    CLIB_EXPECT_EQ_STR(json_get_string(reg, "clib_version"), "1.2.3");
    order = json_get(reg, "dependency_order");
    CLIB_ASSERT_NOT_NULL(order);
    CLIB_ASSERT_EQ_UINT(order->count, 2);
    CLIB_EXPECT_EQ_STR(order->items[0]->text, "core"); /* Abhaengigkeit zuerst */
    CLIB_EXPECT_EQ_STR(order->items[1]->text, "fixture");

    fn = find_function(reg, "fixture::Fixture_Sum");
    CLIB_ASSERT_NOT_NULL(fn);
    CLIB_EXPECT_EQ_STR(json_get_string(fn, "library"), "fixture");
    CLIB_EXPECT_EQ_STR(json_get_string(fn, "example"), "tools/fixture/examples/demo.c");
    CLIB_EXPECT_NOT_NULL(find_function(reg, "core::Clib_Allocate"));
    CLIB_EXPECT_EQ_STR(json_get(json_get(reg, "libraries")->items[1], "sources")->items[0]->text,
                       "tools/fixture/src/fixture.c");

    snprintf(v1_path, sizeof v1_path, "%s/fixture_registry.json", META_TEST_OUT);
    v1 = load(v1_path);
    CLIB_ASSERT_NOT_NULL(v1);
    CLIB_EXPECT_TRUE(json_is_integer(json_get(v1, "schema_version")));
    CLIB_EXPECT_EQ_STR(json_get_string(v1, "header"), "clib/fixture.h");
    CLIB_EXPECT_EQ_STR(json_get_string(v1, "source"), "tools/fixture/src/fixture.c");
    fn = json_get(v1, "functions")->items[1];
    CLIB_EXPECT_EQ_STR(json_get_string(fn, "return_type"), "ClibStatus");
    CLIB_EXPECT_EQ_STR(json_get(fn, "parameters")->items[0]->text, "const int values[]");
    CLIB_EXPECT_EQ_STR(json_get(fn, "parameters")->items[2]->text, "long long *out_sum");
    CLIB_EXPECT_EQ_STR(json_get(json_get(v1, "functions")->items[2], "dependencies")->items[0]->text,
                       "Fixture_Add");

    json_free(v1);
    json_free(reg);
}

CLIB_TEST(gen_check_writes_compilable_assertions)
{
    char output[1024];
    char *text;
    size_t length;

    snprintf(output, sizeof output, "%s/unit_gen_check.c", META_TEST_OUT);
    CLIB_ASSERT_EQ_INT(meta_gen_check(META_TEST_FIXTURES "/good/library.json", output), 0);
    text = read_file(output, &length);
    CLIB_ASSERT_NOT_NULL(text);
    CLIB_EXPECT_TRUE(strstr(text, "CLIB_META_EXPECT_FUNCTION(Fixture_Sum, ClibStatus (*)(const int [ ], size_t, long long *));") != NULL);
    CLIB_EXPECT_TRUE(strstr(text, "_Static_assert((long long)(FIXTURE_GREEN) == 2LL") != NULL);
    CLIB_EXPECT_TRUE(strstr(text, "clib_meta_object_1.y, double: 1") != NULL);
    CLIB_EXPECT_TRUE(strstr(text, "functions[count++] = (clib_meta_function)Fixture_Reset;") != NULL);
    free(text);
}

/* Erzeugt Registry und v1-Datei fuer genau eine Bibliothek (core als Abhaengigkeit). */
static int registry_for(const char *library_json, const char *v1_dir, const char *output)
{
    RegistryOptions o;
    int rc;
    memset(&o, 0, sizeof o);
    sl_init(&o.library_jsons);
    sl_init(&o.source_dirs);
    sl_add(&o.library_jsons, META_TEST_CORE_JSON);
    sl_add(&o.source_dirs, "libs/core");
    sl_add(&o.library_jsons, library_json);
    sl_add(&o.source_dirs, "tools/fixture");
    o.output = output;
    o.v1_dir = v1_dir;
    o.clib_version = "1.2.3";
    rc = meta_registry(&o);
    sl_free(&o.library_jsons);
    sl_free(&o.source_dirs);
    return rc;
}

/* Ersetzt das erste Vorkommen von from durch to (gleiche Laenge). */
static void replace_once(char *text, const char *from, const char *to)
{
    char *p = strstr(text, from);
    if (p != NULL && strlen(from) == strlen(to))
        memcpy(p, to, strlen(to));
}

CLIB_TEST(registry_v3_fields_pass_through_and_v1_is_unchanged)
{
    char dir_v2[1024];
    char dir_v3[1024];
    char out_v2[1024];
    char out_v3[1024];
    char path[1100];
    char *v1_from_v2;
    char *v1_from_v3;
    size_t len_v2 = 0;
    size_t len_v3 = 0;
    JsonValue *reg;
    const JsonValue *fn;

    snprintf(dir_v2, sizeof dir_v2, "%s/v1_from_v2", META_TEST_OUT);
    snprintf(dir_v3, sizeof dir_v3, "%s/v1_from_v3", META_TEST_OUT);
    snprintf(out_v2, sizeof out_v2, "%s/v3_compare_v2.json", META_TEST_OUT);
    snprintf(out_v3, sizeof out_v3, "%s/v3_compare_v3.json", META_TEST_OUT);
    /* Die Ordner legt CMake an (tools/clib_meta/tests/CMakeLists.txt). */
    CLIB_ASSERT_EQ_INT(registry_for(META_TEST_FIXTURES "/good/library.json", dir_v2, out_v2), 0);
    CLIB_ASSERT_EQ_INT(registry_for(META_TEST_FIXTURES "/cases/v3_good.json", dir_v3, out_v3), 0);

    /* Die neuen Felder stehen in der Registry (Schema v2 der Registry-Datei). */
    reg = load(out_v3);
    CLIB_ASSERT_NOT_NULL(reg);
    fn = find_function(reg, "fixture::Fixture_Add");
    CLIB_ASSERT_NOT_NULL(fn);
    CLIB_EXPECT_EQ_STR(json_get_string(json_get(fn, "platforms"), "macos"), "untested");
    CLIB_EXPECT_EQ_STR(json_get(fn, "tests")->items[0]->text, "example.fixture.demo");
    CLIB_EXPECT_EQ_STR(json_get_string(json_get(fn, "known_issues")->items[0], "id"), "TD-01");
    json_free(reg);

    /* v1: bis auf die Angabe der Schemaversion im Hinweis byte-gleich zur v2-Quelle. */
    snprintf(path, sizeof path, "%s/fixture_registry.json", dir_v2);
    v1_from_v2 = read_file(path, &len_v2);
    snprintf(path, sizeof path, "%s/fixture_registry.json", dir_v3);
    v1_from_v3 = read_file(path, &len_v3);
    CLIB_ASSERT_NOT_NULL(v1_from_v2);
    CLIB_ASSERT_NOT_NULL(v1_from_v3);
    CLIB_EXPECT_TRUE(strstr(v1_from_v2, "(Schema v2).") != NULL);
    CLIB_EXPECT_TRUE(strstr(v1_from_v3, "(Schema v3).") != NULL);
    CLIB_EXPECT_TRUE(strstr(v1_from_v3, "platforms") == NULL);
    CLIB_EXPECT_TRUE(strstr(v1_from_v3, "known_issues") == NULL);
    replace_once(v1_from_v3, "(Schema v3).", "(Schema v2).");
    CLIB_EXPECT_EQ_UINT(len_v3, len_v2);
    CLIB_EXPECT_TRUE(len_v2 == len_v3 && memcmp(v1_from_v2, v1_from_v3, len_v2) == 0);
    free(v1_from_v2);
    free(v1_from_v3);
}

CLIB_TEST(semver)
{
    CLIB_EXPECT_TRUE(meta_is_semver("0.1.0"));
    CLIB_EXPECT_TRUE(meta_is_semver("10.20.30"));
    CLIB_EXPECT_FALSE(meta_is_semver("1.2"));
    CLIB_EXPECT_FALSE(meta_is_semver("1.2.3.4"));
    CLIB_EXPECT_FALSE(meta_is_semver("01.2.3"));
    CLIB_EXPECT_FALSE(meta_is_semver("1.2.x"));
    CLIB_EXPECT_FALSE(meta_is_semver("1.2."));
    CLIB_EXPECT_FALSE(meta_is_semver(""));
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(registry_orders_merges_and_exports_v1),
    CLIB_TEST_ENTRY(gen_check_writes_compilable_assertions),
    CLIB_TEST_ENTRY(registry_v3_fields_pass_through_and_v1_is_unchanged),
    CLIB_TEST_ENTRY(semver)
)
