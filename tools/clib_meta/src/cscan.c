#include "cscan.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* ---- Tokens -------------------------------------------------------------- */

typedef struct Token
{
    char *text;
    int line;
    size_t offset;
} Token;

typedef struct TokenList
{
    Token *items;
    size_t count;
    size_t capacity;
} TokenList;

static void tl_add(TokenList *l, const char *text, size_t length, int line, size_t offset)
{
    if (l->count == l->capacity)
    {
        l->capacity = l->capacity == 0 ? 256 : l->capacity * 2;
        l->items = (Token *)xrealloc(l->items, l->capacity * sizeof *l->items);
    }
    l->items[l->count].text = xstrndup(text, length);
    l->items[l->count].line = line;
    l->items[l->count].offset = offset;
    l->count++;
}

static void tl_free(TokenList *l)
{
    size_t i;
    for (i = 0; i < l->count; i++)
        free(l->items[i].text);
    free(l->items);
    l->items = NULL;
    l->count = l->capacity = 0;
}

static bool is_ident_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static bool is_ident_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* Doku-Kommentare (/ * * ... * /) mit Endposition, fuer skeleton. */
typedef struct DocComment
{
    char *text;
    size_t end;
} DocComment;

typedef struct DocList
{
    DocComment *items;
    size_t count;
    size_t capacity;
} DocList;

/*
 * Ersetzt Kommentare (und optional String-/Zeichenliterale sowie
 * Praeprozessorzeilen) durch Leerzeichen. Zeilenumbrueche bleiben erhalten,
 * damit Zeilennummern stimmen.
 */
static char *strip_code(const char *text, bool strip_literals, bool strip_preprocessor,
                        DocList *docs)
{
    size_t n = strlen(text);
    char *out = xstrdup(text);
    size_t i = 0;
    bool line_start = true;

    while (i < n)
    {
        char c = text[i];
        if (c == '/' && i + 1 < n && text[i + 1] == '*')
        {
            size_t start = i;
            size_t j = i + 2;
            while (j + 1 < n && !(text[j] == '*' && text[j + 1] == '/'))
                j++;
            j = (j + 1 < n) ? j + 2 : n;
            if (docs != NULL && j - start >= 5 && text[start + 2] == '*' && text[start + 3] != '/')
            {
                if (docs->count == docs->capacity)
                {
                    docs->capacity = docs->capacity == 0 ? 32 : docs->capacity * 2;
                    docs->items = (DocComment *)xrealloc(docs->items, docs->capacity * sizeof *docs->items);
                }
                docs->items[docs->count].text = xstrndup(text + start + 3, (j - 2) - (start + 3));
                docs->items[docs->count].end = j;
                docs->count++;
            }
            for (; i < j; i++)
                if (out[i] != '\n')
                    out[i] = ' ';
            continue;
        }
        if (c == '/' && i + 1 < n && text[i + 1] == '/')
        {
            while (i < n && text[i] != '\n')
                out[i++] = ' ';
            continue;
        }
        if ((c == '"' || c == '\'') && strip_literals)
        {
            char quote = c;
            out[i++] = ' ';
            while (i < n && text[i] != quote && text[i] != '\n')
            {
                if (text[i] == '\\' && i + 1 < n)
                    out[i++] = ' ';
                out[i++] = ' ';
            }
            if (i < n && text[i] == quote)
                out[i++] = ' ';
            continue;
        }
        if (c == '#' && line_start && strip_preprocessor)
        {
            /* Praeprozessorzeile inklusive Fortsetzungen entfernen. */
            while (i < n && text[i] != '\n')
            {
                if (text[i] == '\\' && i + 1 < n && text[i + 1] == '\n')
                {
                    out[i] = ' ';
                    i += 2; /* Zeilenumbruch bleibt stehen */
                    continue;
                }
                if (text[i] == '/' && i + 1 < n && (text[i + 1] == '*' || text[i + 1] == '/'))
                    break; /* Kommentar am Zeilenende behandelt die Hauptschleife */
                out[i++] = ' ';
            }
            continue;
        }
        if (c == '\n')
            line_start = true;
        else if (c != ' ' && c != '\t' && c != '\r')
            line_start = false;
        i++;
    }
    return out;
}

static void tokenize(const char *code, TokenList *out)
{
    size_t i = 0;
    size_t n = strlen(code);
    int line = 1;

    while (i < n)
    {
        char c = code[i];
        if (c == '\n')
        {
            line++;
            i++;
            continue;
        }
        if (isspace((unsigned char)c))
        {
            i++;
            continue;
        }
        if (is_ident_start(c))
        {
            size_t s = i;
            while (i < n && is_ident_char(code[i]))
                i++;
            tl_add(out, code + s, i - s, line, s);
            continue;
        }
        if (isdigit((unsigned char)c))
        {
            size_t s = i;
            while (i < n && (isalnum((unsigned char)code[i]) || code[i] == '.'))
                i++;
            tl_add(out, code + s, i - s, line, s);
            continue;
        }
        if (c == '.' && i + 2 < n && code[i + 1] == '.' && code[i + 2] == '.')
        {
            tl_add(out, code + i, 3, line, i);
            i += 3;
            continue;
        }
        tl_add(out, code + i, 1, line, i);
        i++;
    }
}

static char *join_tokens(Token *tokens, size_t from, size_t to)
{
    StrBuf b;
    size_t i;

    sb_init(&b);
    for (i = from; i < to; i++)
    {
        if (i > from)
            sb_putc(&b, ' ');
        sb_puts(&b, tokens[i].text);
    }
    return sb_take(&b);
}

char *ctype_canonical(const char *type)
{
    TokenList tl = {NULL, 0, 0};
    char *stripped = strip_code(type, false, false, NULL);
    char *result;

    tokenize(stripped, &tl);
    result = join_tokens(tl.items, 0, tl.count);
    tl_free(&tl);
    free(stripped);
    return result;
}

/* ---- Deklarationen -------------------------------------------------------- */

void cdecl_free(CDecl *decl)
{
    size_t i;
    free(decl->name);
    free(decl->return_type);
    for (i = 0; i < decl->param_count; i++)
    {
        free(decl->params[i].name);
        free(decl->params[i].type);
    }
    free(decl->params);
    free(decl->doc);
    memset(decl, 0, sizeof *decl);
}

void cdecl_list_free(CDeclList *list)
{
    size_t i;
    for (i = 0; i < list->count; i++)
        cdecl_free(&list->items[i]);
    free(list->items);
    list->items = NULL;
    list->count = list->capacity = 0;
}

static const char *const type_words[] = {
    "void", "char", "short", "int", "long", "float", "double", "signed", "unsigned",
    "_Bool", "bool", "const", "volatile", "restrict", "struct", "union", "enum", NULL};

static bool is_type_word(const char *text)
{
    size_t i;
    for (i = 0; type_words[i] != NULL; i++)
        if (strcmp(text, type_words[i]) == 0)
            return true;
    return false;
}

/* Zerlegt einen Parameter (tokens[from..to)) in Typ und Namen. */
static bool parse_param(Token *t, size_t from, size_t to, CParam *out, char *error, size_t error_size)
{
    size_t name_index = to;
    size_t i;
    StrBuf b;
    bool first = true;

    for (i = from; i < to; i++)
    {
        if (strcmp(t[i].text, "(") == 0)
        {
            snprintf(error, error_size,
                     "Funktionszeiger-Parameter bitte ueber typedef deklarieren");
            return false;
        }
    }
    /* Name: letzter Bezeichner vor optionalen [ ... ] */
    i = to;
    while (i > from && strcmp(t[i - 1].text, "]") == 0)
    {
        while (i > from && strcmp(t[i - 1].text, "[") != 0)
            i--;
        if (i > from)
            i--;
    }
    if (i > from && (i - from) >= 2 && is_ident_start(t[i - 1].text[0]) && !is_type_word(t[i - 1].text))
        name_index = i - 1;

    sb_init(&b);
    for (i = from; i < to; i++)
    {
        if (i == name_index)
            continue;
        if (!first)
            sb_putc(&b, ' ');
        sb_puts(&b, t[i].text);
        first = false;
    }
    out->type = sb_take(&b);
    out->name = name_index < to ? xstrdup(t[name_index].text) : NULL;
    return true;
}

/* Zerlegt tokens[from..to) = "<rueckgabe> name ( params )". */
static bool parse_decl_tokens(Token *t, size_t from, size_t to, CDecl *out, char *error,
                              size_t error_size)
{
    size_t i;
    size_t open = to;
    size_t close = to;
    int depth = 0;
    size_t params_alloc = 0;
    size_t start;
    StrBuf ret;
    bool first = true;

    memset(out, 0, sizeof *out);
    for (i = from; i < to; i++)
    {
        if (strcmp(t[i].text, "(") == 0 && i > from && is_ident_start(t[i - 1].text[0]) &&
            !str_starts_with(t[i - 1].text, "CLIB_"))
        {
            open = i;
            break;
        }
        if (strcmp(t[i].text, "(") == 0)
        {
            /* Attribut-Makro wie CLIB_DEPRECATED("...") ueberspringen */
            int d = 0;
            for (; i < to; i++)
            {
                if (strcmp(t[i].text, "(") == 0)
                    d++;
                else if (strcmp(t[i].text, ")") == 0 && --d == 0)
                    break;
            }
        }
    }
    if (open == to || open == from)
    {
        snprintf(error, error_size, "keine Funktionsdeklaration erkannt");
        return false;
    }
    for (i = open; i < to; i++)
    {
        if (strcmp(t[i].text, "(") == 0)
            depth++;
        else if (strcmp(t[i].text, ")") == 0 && --depth == 0)
        {
            close = i;
            break;
        }
    }
    if (close == to)
    {
        snprintf(error, error_size, "Klammer nicht geschlossen");
        return false;
    }

    /* Rueckgabetyp: alles vor dem Namen ohne Attribut-Makros CLIB_X(...) */
    sb_init(&ret);
    for (i = from; i < open - 1; i++)
    {
        if (str_starts_with(t[i].text, "CLIB_") && i + 1 < open - 1 && strcmp(t[i + 1].text, "(") == 0)
        {
            int d = 0;
            for (i = i + 1; i < open - 1; i++)
            {
                if (strcmp(t[i].text, "(") == 0)
                    d++;
                else if (strcmp(t[i].text, ")") == 0 && --d == 0)
                    break;
            }
            continue;
        }
        if (!first)
            sb_putc(&ret, ' ');
        sb_puts(&ret, t[i].text);
        first = false;
    }
    out->return_type = sb_take(&ret);
    out->name = xstrdup(t[open - 1].text);
    out->line = t[open - 1].line;
    if (out->return_type[0] == '\0')
    {
        snprintf(error, error_size, "Rueckgabetyp fehlt bei %s", out->name);
        return false;
    }

    /* Parameter */
    start = open + 1;
    depth = 0;
    if (close == open + 1 || (close == open + 2 && strcmp(t[open + 1].text, "void") == 0))
        return true; /* keine Parameter */
    for (i = open + 1; i <= close; i++)
    {
        const char *s = t[i].text;
        if (strcmp(s, "(") == 0 || strcmp(s, "[") == 0)
            depth++;
        else if ((strcmp(s, ")") == 0 || strcmp(s, "]") == 0) && i < close)
            depth--;
        if ((strcmp(s, ",") == 0 && depth == 0) || i == close)
        {
            if (i == start)
            {
                snprintf(error, error_size, "leerer Parameter in %s", out->name);
                return false;
            }
            if (i - start == 1 && strcmp(t[start].text, "...") == 0)
            {
                out->variadic = true;
            }
            else
            {
                if (out->param_count == params_alloc)
                {
                    params_alloc = params_alloc == 0 ? 4 : params_alloc * 2;
                    out->params = (CParam *)xrealloc(out->params, params_alloc * sizeof *out->params);
                }
                if (!parse_param(t, start, i, &out->params[out->param_count], error, error_size))
                    return false;
                out->param_count++;
            }
            start = i + 1;
        }
    }
    return true;
}

bool cparse_signature(const char *signature, CDecl *out, char *error, size_t error_size)
{
    TokenList tl = {NULL, 0, 0};
    char *stripped = strip_code(signature, false, false, NULL);
    size_t end;
    bool ok;

    tokenize(stripped, &tl);
    free(stripped);
    end = tl.count;
    if (end > 0 && strcmp(tl.items[end - 1].text, ";") == 0)
        end--;
    ok = parse_decl_tokens(tl.items, 0, end, out, error, error_size);
    if (!ok)
        cdecl_free(out);
    tl_free(&tl);
    return ok;
}

void cscan_declarations(const char *text, const char *display_name, const char *api_macro,
                        CDeclList *out, Diag *diag)
{
    DocList docs = {NULL, 0, 0};
    char *code = strip_code(text, false, true, &docs);
    TokenList tl = {NULL, 0, 0};
    size_t i;
    size_t last_boundary = 0;

    tokenize(code, &tl);
    for (i = 0; i < tl.count; i++)
    {
        const char *s = tl.items[i].text;
        if (strcmp(s, ";") == 0 || strcmp(s, "}") == 0 || strcmp(s, "{") == 0)
        {
            last_boundary = tl.items[i].offset;
            continue;
        }
        if (strcmp(s, api_macro) == 0)
        {
            size_t j;
            int depth = 0;
            CDecl decl;
            char error[256];
            size_t k;

            for (j = i + 1; j < tl.count; j++)
            {
                const char *u = tl.items[j].text;
                if (strcmp(u, "(") == 0)
                    depth++;
                else if (strcmp(u, ")") == 0)
                    depth--;
                else if (depth == 0 && (strcmp(u, ";") == 0 || strcmp(u, "{") == 0))
                    break;
            }
            if (j == tl.count)
            {
                diag_error(diag, display_name, tl.items[i].line, "META-HEADER",
                           "Deklaration nach %s ohne abschliessendes ';'", api_macro);
                break;
            }
            if (!parse_decl_tokens(tl.items, i + 1, j, &decl, error, sizeof error))
            {
                diag_error(diag, display_name, tl.items[i].line, "META-HEADER", "%s", error);
                cdecl_free(&decl);
            }
            else
            {
                /* Doku-Kommentar: der letzte vor der Deklaration und nach der vorigen. */
                for (k = docs.count; k > 0; k--)
                {
                    if (docs.items[k - 1].end <= tl.items[i].offset)
                    {
                        if (docs.items[k - 1].end > last_boundary)
                            decl.doc = xstrdup(docs.items[k - 1].text);
                        break;
                    }
                }
                if (out->count == out->capacity)
                {
                    out->capacity = out->capacity == 0 ? 16 : out->capacity * 2;
                    out->items = (CDecl *)xrealloc(out->items, out->capacity * sizeof *out->items);
                }
                out->items[out->count++] = decl;
            }
            if (strcmp(tl.items[j].text, "{") == 0)
            {
                /* Funktionsrumpf (z. B. inline) ueberspringen */
                int braces = 0;
                for (; j < tl.count; j++)
                {
                    if (strcmp(tl.items[j].text, "{") == 0)
                        braces++;
                    else if (strcmp(tl.items[j].text, "}") == 0 && --braces == 0)
                        break;
                }
            }
            i = j < tl.count ? j : tl.count;
            if (i < tl.count)
                last_boundary = tl.items[i].offset;
        }
    }
    for (i = 0; i < docs.count; i++)
        free(docs.items[i].text);
    free(docs.items);
    tl_free(&tl);
    free(code);
}

/* ---- Includes und Speicheraufrufe ----------------------------------------- */

size_t cscan_includes(const char *text, CInclude **out_items)
{
    char *code = strip_code(text, false, false, NULL);
    const char *p = code;
    int line = 1;
    size_t count = 0;
    size_t capacity = 0;
    CInclude *items = NULL;
    bool line_start = true;

    for (; *p != '\0'; p++)
    {
        if (*p == '\n')
        {
            line++;
            line_start = true;
            continue;
        }
        if (line_start && *p == '#')
        {
            const char *q = p + 1;
            while (*q == ' ' || *q == '\t')
                q++;
            if (strncmp(q, "include", 7) == 0)
            {
                char close;
                const char *s;
                q += 7;
                while (*q == ' ' || *q == '\t')
                    q++;
                close = *q == '"' ? '"' : (*q == '<' ? '>' : '\0');
                if (close != '\0')
                {
                    s = ++q;
                    while (*q != '\0' && *q != close && *q != '\n')
                        q++;
                    if (*q == close)
                    {
                        if (count == capacity)
                        {
                            capacity = capacity == 0 ? 16 : capacity * 2;
                            items = (CInclude *)xrealloc(items, capacity * sizeof *items);
                        }
                        items[count].path = xstrndup(s, (size_t)(q - s));
                        items[count].line = line;
                        count++;
                    }
                }
            }
        }
        if (*p != ' ' && *p != '\t' && *p != '\r')
            line_start = false;
    }
    free(code);
    *out_items = items;
    return count;
}

void cscan_raw_allocations(const char *text, const char *display_name, Diag *diag)
{
    static const char *const names[] = {"malloc", "calloc", "realloc", "free", NULL};
    char *code = strip_code(text, true, false, NULL);
    TokenList tl = {NULL, 0, 0};
    size_t i;
    size_t k;

    tokenize(code, &tl);
    for (i = 0; i + 1 < tl.count; i++)
    {
        if (strcmp(tl.items[i + 1].text, "(") != 0)
            continue;
        if (i > 0 && (strcmp(tl.items[i - 1].text, ".") == 0 || strcmp(tl.items[i - 1].text, ">") == 0))
            continue; /* Strukturfeld wie a->free(...) */
        for (k = 0; names[k] != NULL; k++)
        {
            if (strcmp(tl.items[i].text, names[k]) == 0)
            {
                diag_error(diag, display_name, tl.items[i].line, "META-ALLOC",
                           "direkter Aufruf von %s(); Speicher nur ueber ClibAllocator holen",
                           names[k]);
            }
        }
    }
    tl_free(&tl);
    free(code);
}

/* ---- Doku-Kommentare -------------------------------------------------------- */

static char *clean_doc_text(const char *start, size_t length)
{
    StrBuf b;
    size_t i;
    bool space = false;

    sb_init(&b);
    for (i = 0; i < length; i++)
    {
        char c = start[i];
        if (c == '*' && (i == 0 || start[i - 1] == '\n' || isspace((unsigned char)start[i - 1])) &&
            (i + 1 >= length || isspace((unsigned char)start[i + 1])))
            continue; /* fuehrender Stern einer Kommentarzeile */
        if (isspace((unsigned char)c))
        {
            space = b.length > 0;
            continue;
        }
        if (space)
            sb_putc(&b, ' ');
        space = false;
        sb_putc(&b, c);
    }
    return sb_take(&b);
}

static const char *find_tag_end(const char *p)
{
    const char *q = p;
    while (*q != '\0')
    {
        if (*q == '@' && (q == p || isspace((unsigned char)q[-1])))
            return q;
        q++;
    }
    return q;
}

char *cdoc_brief(const char *doc)
{
    const char *p;
    if (doc == NULL || (p = strstr(doc, "@brief")) == NULL)
        return NULL;
    p += 6;
    return clean_doc_text(p, (size_t)(find_tag_end(p) - p));
}

char *cdoc_param(const char *doc, const char *param_name)
{
    const char *p = doc;
    size_t n = strlen(param_name);

    while (p != NULL && (p = strstr(p, "@param")) != NULL)
    {
        const char *q = p + 6;
        if (*q == '[')
        {
            while (*q != '\0' && *q != ']')
                q++;
            if (*q == ']')
                q++;
        }
        while (*q == ' ' || *q == '\t')
            q++;
        if (strncmp(q, param_name, n) == 0 && !is_ident_char(q[n]))
        {
            q += n;
            return clean_doc_text(q, (size_t)(find_tag_end(q) - q));
        }
        p = q;
    }
    return NULL;
}
