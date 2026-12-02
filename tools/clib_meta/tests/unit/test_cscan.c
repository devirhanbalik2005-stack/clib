#include <stdlib.h>
#include <string.h>

#include "clib_test.h"
#include "cscan.h"

static const char *const header_text =
    "#ifndef X_H\n"
    "#define X_H \\\n"
    "    1\n"
    "#include \"clib/core/status.h\"\n"
    "#include <stddef.h>\n"
    "/** @brief Erste Funktion.\n"
    " *  @param[in] a  Wert a.\n"
    " *  @param[out] out_b Ergebnis. */\n"
    "XAPI int X_First(int a, long *out_b);\n"
    "// Kommentar mit XAPI int X_Fake(void);\n"
    "XAPI CLIB_DEPRECATED(\"X_First verwenden\") const char *X_Old(const int values[],\n"
    "                                                   size_t count);\n"
    "XAPI void X_None(void);\n"
    "XAPI int X_Var(const char *format, ...);\n"
    "static inline int helper(int v) { return v; }\n"
    "XAPI unsigned long long X_Wide(unsigned int value, struct Thing *thing);\n"
    "#endif\n";

CLIB_TEST(finds_declarations)
{
    Diag d = {0, 0};
    CDeclList list = {NULL, 0, 0};

    cscan_declarations(header_text, "x.h", "XAPI", &list, &d);
    CLIB_ASSERT_EQ_UINT(d.errors, 0);
    CLIB_ASSERT_EQ_UINT(list.count, 5);

    CLIB_EXPECT_EQ_STR(list.items[0].name, "X_First");
    CLIB_EXPECT_EQ_STR(list.items[0].return_type, "int");
    CLIB_EXPECT_EQ_INT(list.items[0].line, 9);
    CLIB_ASSERT_EQ_UINT(list.items[0].param_count, 2);
    CLIB_EXPECT_EQ_STR(list.items[0].params[1].name, "out_b");
    CLIB_EXPECT_EQ_STR(list.items[0].params[1].type, "long *");

    CLIB_EXPECT_EQ_STR(list.items[1].name, "X_Old");
    CLIB_EXPECT_EQ_STR(list.items[1].return_type, "const char *"); /* Attribut-Makro entfernt */
    CLIB_EXPECT_EQ_STR(list.items[1].params[0].name, "values");
    CLIB_EXPECT_EQ_STR(list.items[1].params[0].type, "const int [ ]");
    CLIB_EXPECT_NULL(list.items[1].doc); /* Kommentar davor ist kein Doku-Kommentar */

    CLIB_EXPECT_EQ_UINT(list.items[2].param_count, 0);
    CLIB_EXPECT_TRUE(list.items[3].variadic);
    CLIB_EXPECT_EQ_UINT(list.items[3].param_count, 1);
    CLIB_EXPECT_EQ_STR(list.items[4].return_type, "unsigned long long");
    CLIB_EXPECT_EQ_STR(list.items[4].params[0].type, "unsigned int");
    CLIB_EXPECT_EQ_STR(list.items[4].params[1].type, "struct Thing *");
    cdecl_list_free(&list);
}

CLIB_TEST(reads_doc_comments)
{
    Diag d = {0, 0};
    CDeclList list = {NULL, 0, 0};
    char *brief;
    char *param;

    cscan_declarations(header_text, "x.h", "XAPI", &list, &d);
    CLIB_ASSERT_NOT_NULL(list.items[0].doc);
    brief = cdoc_brief(list.items[0].doc);
    param = cdoc_param(list.items[0].doc, "out_b");
    CLIB_EXPECT_EQ_STR(brief, "Erste Funktion.");
    CLIB_EXPECT_EQ_STR(param, "Ergebnis.");
    CLIB_EXPECT_NULL(cdoc_param(list.items[0].doc, "gibt_es_nicht"));
    free(brief);
    free(param);
    cdecl_list_free(&list);
}

CLIB_TEST(reports_unnamed_and_function_pointer_params)
{
    Diag d = {0, 0};
    CDeclList list = {NULL, 0, 0};

    cscan_declarations("API void f(int (*cb)(void));\nAPI void g(int);\n", "y.h", "API", &list, &d);
    CLIB_EXPECT_EQ_UINT(d.errors, 1); /* Funktionszeiger */
    CLIB_ASSERT_EQ_UINT(list.count, 1);
    CLIB_EXPECT_NULL(list.items[0].params[0].name); /* g(int): ohne Namen */
    cdecl_list_free(&list);
}

CLIB_TEST(parses_signatures)
{
    CDecl decl;
    char error[256];

    CLIB_ASSERT_TRUE(cparse_signature("ClibStatus Clib_Allocate(const ClibAllocator *allocator, size_t size, void **out_block)",
                                      &decl, error, sizeof error));
    CLIB_EXPECT_EQ_STR(decl.name, "Clib_Allocate");
    CLIB_EXPECT_EQ_STR(decl.return_type, "ClibStatus");
    CLIB_EXPECT_EQ_STR(decl.params[0].type, "const ClibAllocator *");
    CLIB_EXPECT_EQ_STR(decl.params[2].type, "void * *");
    CLIB_EXPECT_EQ_STR(decl.params[2].name, "out_block");
    cdecl_free(&decl);

    CLIB_ASSERT_TRUE(cparse_signature("long X(void);", &decl, error, sizeof error));
    CLIB_EXPECT_EQ_UINT(decl.param_count, 0);
    cdecl_free(&decl);

    CLIB_EXPECT_FALSE(cparse_signature("int X(int a", &decl, error, sizeof error));
    CLIB_EXPECT_FALSE(cparse_signature("X(int a)", &decl, error, sizeof error));
    CLIB_EXPECT_FALSE(cparse_signature("int", &decl, error, sizeof error));
}

CLIB_TEST(canonical_types)
{
    char *a = ctype_canonical("const   char*");
    char *b = ctype_canonical("const char *");
    char *c = ctype_canonical("void * * ");
    CLIB_EXPECT_EQ_STR(a, b);
    CLIB_EXPECT_EQ_STR(c, "void * *");
    free(a);
    free(b);
    free(c);
}

CLIB_TEST(finds_includes)
{
    CInclude *items = NULL;
    size_t i;
    size_t n = cscan_includes("#include \"clib/core.h\"\n  #  include <stdio.h>\n"
                              "/* #include \"nicht.h\" */\nint x;\n#include \"clib/sort_legacy.h\"\n",
                              &items);

    CLIB_ASSERT_EQ_UINT(n, 3);
    CLIB_EXPECT_EQ_STR(items[0].path, "clib/core.h");
    CLIB_EXPECT_EQ_INT(items[0].line, 1);
    CLIB_EXPECT_EQ_STR(items[1].path, "stdio.h");
    CLIB_EXPECT_EQ_STR(items[2].path, "clib/sort_legacy.h");
    CLIB_EXPECT_EQ_INT(items[2].line, 5);
    for (i = 0; i < n; i++)
        free(items[i].path);
    free(items);
}

CLIB_TEST(finds_raw_allocations_only_in_code)
{
    Diag d = {0, 0};

    cscan_raw_allocations("/* malloc(1) */\n// free(p)\nconst char *s = \"calloc(\";\n"
                          "a->free(p); b.realloc(q);\nfree(p);\nvoid *x = malloc(4);\n",
                          "z.c", &d);
    CLIB_EXPECT_EQ_UINT(d.errors, 2); /* free(p) und malloc(4) */
}

CLIB_TEST_MAIN(
    CLIB_TEST_ENTRY(finds_declarations),
    CLIB_TEST_ENTRY(reads_doc_comments),
    CLIB_TEST_ENTRY(reports_unnamed_and_function_pointer_params),
    CLIB_TEST_ENTRY(parses_signatures),
    CLIB_TEST_ENTRY(canonical_types),
    CLIB_TEST_ENTRY(finds_includes),
    CLIB_TEST_ENTRY(finds_raw_allocations_only_in_code)
)
