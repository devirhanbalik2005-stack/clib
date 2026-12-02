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
    CLIB_TEST_ENTRY(semver)
)
