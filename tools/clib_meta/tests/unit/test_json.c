#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "clib_test.h"
#include "json.h"
#include "util.h"

static JsonValue *parse(const char *text, char *error, size_t size)
{
    return json_parse(text, strlen(text), error, size);
}

CLIB_TEST(parses_all_value_types)
{
    char error[256];
    JsonValue *v = parse("{\"a\": 1, \"b\": -2.5e1, \"c\": \"x\", \"d\": true, \"e\": false,"
                         " \"f\": null, \"g\": [1, [2]], \"h\": {}}",
                         error, sizeof error);

    CLIB_ASSERT_NOT_NULL(v);
    CLIB_EXPECT_EQ_INT(v->type, JSON_OBJECT);
    CLIB_EXPECT_EQ_UINT(v->count, 8);
    CLIB_EXPECT_TRUE(json_is_integer(json_get(v, "a")));
    CLIB_EXPECT_FALSE(json_is_integer(json_get(v, "b")));
    CLIB_EXPECT_NEAR(json_get(v, "b")->number, -25.0, 0.0);
    CLIB_EXPECT_EQ_STR(json_get_string(v, "c"), "x");
    CLIB_EXPECT_TRUE(json_get(v, "d")->boolean);
    CLIB_EXPECT_FALSE(json_get(v, "e")->boolean);
    CLIB_EXPECT_EQ_INT(json_get(v, "f")->type, JSON_NULL);
    CLIB_EXPECT_EQ_UINT(json_get(v, "g")->count, 2);
    CLIB_EXPECT_EQ_INT(json_get(v, "h")->type, JSON_OBJECT);
    CLIB_EXPECT_NULL(json_get(v, "fehlt"));
    CLIB_EXPECT_NULL(json_get_string(v, "a")); /* keine Zeichenkette */
    json_free(v);
}

CLIB_TEST(keeps_key_order_and_lines)
{
    char error[256];
    JsonValue *v = parse("{\n  \"z\": 1,\n  \"a\": {\n    \"q\": 2\n  }\n}", error, sizeof error);

    CLIB_ASSERT_NOT_NULL(v);
    CLIB_EXPECT_EQ_STR(v->keys[0], "z");
    CLIB_EXPECT_EQ_STR(v->keys[1], "a");
    CLIB_EXPECT_EQ_INT(json_get(v, "z")->line, 2);
    CLIB_EXPECT_EQ_INT(json_get(json_get(v, "a"), "q")->line, 4);
    json_free(v);
}

CLIB_TEST(decodes_escapes_and_utf8)
{
    char error[256];
    JsonValue *v = parse("[\"\\u00e4\\n\\t\\\"\\\\\\/\", \"\\ud83d\\ude00\", \"\xc3\xbc\"]", error,
                         sizeof error);

    CLIB_ASSERT_NOT_NULL(v);
    CLIB_EXPECT_EQ_STR(v->items[0]->text, "\xc3\xa4\n\t\"\\/");
    CLIB_EXPECT_EQ_STR(v->items[1]->text, "\xf0\x9f\x98\x80"); /* U+1F600 */
    CLIB_EXPECT_EQ_STR(v->items[2]->text, "\xc3\xbc");
    json_free(v);
}

CLIB_TEST(skips_utf8_bom)
{
    char error[256];
    JsonValue *v = parse("\xEF\xBB\xBF{\"a\": 1}", error, sizeof error);
    CLIB_ASSERT_NOT_NULL(v);
    CLIB_EXPECT_EQ_UINT(v->count, 1);
    json_free(v);
}

CLIB_TEST(rejects_invalid_input_with_line)
{
    static const char *const bad[] = {
        "{\"a\": 1,}",           /* Komma am Ende */
        "{\"a\": 1, \"a\": 2}",  /* doppelter Schluessel */
        "[1, 2",                 /* nicht geschlossen */
        "\"offen",               /* Zeichenkette offen */
        "{\"a\" 1}",             /* Doppelpunkt fehlt */
        "01",                    /* fuehrende Null */
        "[1] 2",                 /* Rest nach dem Wert */
        "\"\\ud800\"",           /* halbes Ersatzpaar */
        "\"\\x\"",               /* unbekannte Escape-Folge */
        "tru",                   /* unvollstaendiges Literal */
        "",                      /* leer */
        NULL};
    size_t i;

    for (i = 0; bad[i] != NULL; i++)
    {
        char error[256] = "";
        JsonValue *v = parse(bad[i], error, sizeof error);
        CLIB_EXPECT_NULL(v);
        CLIB_EXPECT_TRUE(strncmp(error, "Zeile ", 6) == 0);
        json_free(v);
    }
    {
        char error[256] = "";
        JsonValue *v = parse("{\n\n  \"a\": ]\n}", error, sizeof error);
        CLIB_EXPECT_NULL(v);
        CLIB_EXPECT_TRUE(strncmp(error, "Zeile 3", 7) == 0);
    }
}

CLIB_TEST(rejects_excessive_nesting)
{
    char error[256];
    char text[600];
    JsonValue *v;

    memset(text, '[', 300);
    text[300] = '\0';
    v = parse(text, error, sizeof error);
    CLIB_EXPECT_NULL(v);
    CLIB_EXPECT_TRUE(strstr(error, "Verschachtelung") != NULL);
}

CLIB_TEST(build_write_and_read_back)
{
    char error[256];
    char path[1024];
    JsonValue *root = json_new(JSON_OBJECT);
    JsonValue *list = json_new(JSON_ARRAY);
    JsonValue *back;
    FILE *f;
    size_t length;
    char *text;

    json_append(list, json_new_string("a\"b\\c\n\x01"));
    json_append(list, json_new_int(-42));
    json_append(list, json_new_bool(true));
    json_append(list, json_new(JSON_NULL));
    json_set(root, "liste", list);
    json_set(root, "name", json_new_string("\xc3\xa4"));
    json_set(root, "name", json_new_string("ersetzt")); /* gleicher Schluessel ersetzt */
    json_set(root, "leer", json_new(JSON_OBJECT));

    snprintf(path, sizeof path, "%s/json_roundtrip.json", META_TEST_OUT);
    f = fopen(path, "wb");
    CLIB_ASSERT_NOT_NULL(f);
    json_write(f, root);
    fclose(f);

    text = read_file(path, &length);
    CLIB_ASSERT_NOT_NULL(text);
    back = json_parse(text, length, error, sizeof error);
    CLIB_ASSERT_NOT_NULL(back);
    CLIB_EXPECT_EQ_UINT(back->count, 3);
    CLIB_EXPECT_EQ_STR(json_get_string(back, "name"), "ersetzt");
    CLIB_EXPECT_EQ_STR(json_get(back, "liste")->items[0]->text, "a\"b\\c\n\x01");
    CLIB_EXPECT_NEAR(json_get(back, "liste")->items[1]->number, -42.0, 0.0);
    CLIB_EXPECT_EQ_INT(json_get(back, "liste")->items[3]->type, JSON_NULL);

    {
        JsonValue *copy = json_clone(back);
        CLIB_EXPECT_EQ_UINT(copy->count, back->count);
        json_free(copy);
    }
    json_free(back);
    json_free(root);
    free(text);
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(parses_all_value_types),
    CLIB_TEST_ENTRY(keeps_key_order_and_lines),
    CLIB_TEST_ENTRY(decodes_escapes_and_utf8),
    CLIB_TEST_ENTRY(skips_utf8_bom),
    CLIB_TEST_ENTRY(rejects_invalid_input_with_line),
    CLIB_TEST_ENTRY(rejects_excessive_nesting),
    CLIB_TEST_ENTRY(build_write_and_read_back)
)
