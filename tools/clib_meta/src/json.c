#include "json.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

/* ---- Erzeugen ------------------------------------------------------------ */

JsonValue *json_new(JsonType type)
{
    JsonValue *v = (JsonValue *)xcalloc(1, sizeof *v);
    v->type = type;
    return v;
}

JsonValue *json_new_string(const char *text)
{
    JsonValue *v = json_new(JSON_STRING);
    v->text = xstrdup(text != NULL ? text : "");
    return v;
}

JsonValue *json_new_number(double number)
{
    char buffer[64];
    JsonValue *v = json_new(JSON_NUMBER);
    v->number = number;
    snprintf(buffer, sizeof buffer, "%.17g", number);
    v->text = xstrdup(buffer);
    return v;
}

JsonValue *json_new_int(long long number)
{
    char buffer[32];
    JsonValue *v = json_new(JSON_NUMBER);
    v->number = (double)number;
    snprintf(buffer, sizeof buffer, "%lld", number);
    v->text = xstrdup(buffer);
    return v;
}

JsonValue *json_new_bool(bool value)
{
    JsonValue *v = json_new(JSON_BOOL);
    v->boolean = value;
    return v;
}

static void json_grow(JsonValue *container)
{
    if (container->count == container->capacity)
    {
        size_t cap = container->capacity == 0 ? 8 : container->capacity * 2;
        container->items = (JsonValue **)xrealloc(container->items, cap * sizeof *container->items);
        if (container->type == JSON_OBJECT)
        {
            container->keys = (char **)xrealloc(container->keys, cap * sizeof *container->keys);
        }
        container->capacity = cap;
    }
}

void json_append(JsonValue *array, JsonValue *item)
{
    json_grow(array);
    array->items[array->count++] = item;
}

void json_set(JsonValue *object, const char *key, JsonValue *value)
{
    size_t i;

    for (i = 0; i < object->count; i++)
    {
        if (strcmp(object->keys[i], key) == 0)
        {
            json_free(object->items[i]);
            object->items[i] = value;
            return;
        }
    }
    json_grow(object);
    object->keys[object->count] = xstrdup(key);
    object->items[object->count] = value;
    object->count++;
}

JsonValue *json_clone(const JsonValue *value)
{
    JsonValue *copy;
    size_t i;

    if (value == NULL)
    {
        return NULL;
    }
    copy = json_new(value->type);
    copy->line = value->line;
    copy->boolean = value->boolean;
    copy->number = value->number;
    copy->text = value->text != NULL ? xstrdup(value->text) : NULL;
    for (i = 0; i < value->count; i++)
    {
        if (value->type == JSON_OBJECT)
        {
            json_set(copy, value->keys[i], json_clone(value->items[i]));
        }
        else
        {
            json_append(copy, json_clone(value->items[i]));
        }
    }
    return copy;
}

void json_free(JsonValue *value)
{
    size_t i;

    if (value == NULL)
    {
        return;
    }
    for (i = 0; i < value->count; i++)
    {
        json_free(value->items[i]);
        if (value->keys != NULL)
        {
            free(value->keys[i]);
        }
    }
    free(value->items);
    free(value->keys);
    free(value->text);
    free(value);
}

/* ---- Zugriff ------------------------------------------------------------- */

JsonValue *json_get(const JsonValue *object, const char *key)
{
    size_t i;

    if (object == NULL || object->type != JSON_OBJECT)
    {
        return NULL;
    }
    for (i = 0; i < object->count; i++)
    {
        if (strcmp(object->keys[i], key) == 0)
        {
            return object->items[i];
        }
    }
    return NULL;
}

const char *json_get_string(const JsonValue *object, const char *key)
{
    const JsonValue *v = json_get(object, key);
    return (v != NULL && v->type == JSON_STRING) ? v->text : NULL;
}

bool json_is_integer(const JsonValue *value)
{
    return value != NULL && value->type == JSON_NUMBER && value->text != NULL &&
           strpbrk(value->text, ".eE") == NULL;
}

/* ---- Lesen --------------------------------------------------------------- */

typedef struct Parser
{
    const char *text;
    size_t length;
    size_t pos;
    int line;
    int depth;
    char *error;
    size_t error_size;
    bool failed;
} Parser;

static void parse_fail(Parser *p, const char *format, ...) META_PRINTF(2, 3);

static void parse_fail(Parser *p, const char *format, ...)
{
    va_list args;
    int used;

    if (p->failed)
    {
        return;
    }
    p->failed = true;
    used = snprintf(p->error, p->error_size, "Zeile %d: ", p->line);
    if (used < 0 || (size_t)used >= p->error_size)
    {
        return;
    }
    va_start(args, format);
    vsnprintf(p->error + used, p->error_size - (size_t)used, format, args);
    va_end(args);
}

static void skip_ws(Parser *p)
{
    while (p->pos < p->length)
    {
        char c = p->text[p->pos];
        if (c == '\n')
        {
            p->line++;
        }
        else if (c != ' ' && c != '\t' && c != '\r')
        {
            return;
        }
        p->pos++;
    }
}

static bool match_literal(Parser *p, const char *literal)
{
    size_t n = strlen(literal);
    if (p->length - p->pos >= n && memcmp(p->text + p->pos, literal, n) == 0)
    {
        p->pos += n;
        return true;
    }
    return false;
}

static int hex_value(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static bool read_hex4(Parser *p, unsigned *out)
{
    unsigned v = 0;
    int i;

    if (p->length - p->pos < 4)
    {
        return false;
    }
    for (i = 0; i < 4; i++)
    {
        int h = hex_value(p->text[p->pos + (size_t)i]);
        if (h < 0)
        {
            return false;
        }
        v = (v << 4) | (unsigned)h;
    }
    p->pos += 4;
    *out = v;
    return true;
}

static void put_utf8(StrBuf *b, unsigned cp)
{
    if (cp < 0x80)
    {
        sb_putc(b, (char)cp);
    }
    else if (cp < 0x800)
    {
        sb_putc(b, (char)(0xC0 | (cp >> 6)));
        sb_putc(b, (char)(0x80 | (cp & 0x3F)));
    }
    else if (cp < 0x10000)
    {
        sb_putc(b, (char)(0xE0 | (cp >> 12)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        sb_putc(b, (char)(0x80 | (cp & 0x3F)));
    }
    else
    {
        sb_putc(b, (char)(0xF0 | (cp >> 18)));
        sb_putc(b, (char)(0x80 | ((cp >> 12) & 0x3F)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3F)));
        sb_putc(b, (char)(0x80 | (cp & 0x3F)));
    }
}

static char *parse_string_raw(Parser *p)
{
    StrBuf b;

    sb_init(&b);
    p->pos++; /* oeffnendes " */
    while (p->pos < p->length)
    {
        unsigned char c = (unsigned char)p->text[p->pos++];
        if (c == '"')
        {
            return sb_take(&b);
        }
        if (c < 0x20)
        {
            parse_fail(p, "Steuerzeichen in Zeichenkette");
            break;
        }
        if (c != '\\')
        {
            sb_putc(&b, (char)c);
            continue;
        }
        if (p->pos >= p->length)
        {
            break;
        }
        c = (unsigned char)p->text[p->pos++];
        switch (c)
        {
            case '"': sb_putc(&b, '"'); break;
            case '\\': sb_putc(&b, '\\'); break;
            case '/': sb_putc(&b, '/'); break;
            case 'b': sb_putc(&b, '\b'); break;
            case 'f': sb_putc(&b, '\f'); break;
            case 'n': sb_putc(&b, '\n'); break;
            case 'r': sb_putc(&b, '\r'); break;
            case 't': sb_putc(&b, '\t'); break;
            case 'u':
            {
                unsigned cp;
                if (!read_hex4(p, &cp))
                {
                    parse_fail(p, "ungueltige \\u-Folge");
                    sb_free(&b);
                    return NULL;
                }
                if (cp >= 0xD800 && cp <= 0xDBFF)
                {
                    unsigned low;
                    if (!match_literal(p, "\\u") || !read_hex4(p, &low) || low < 0xDC00 ||
                        low > 0xDFFF)
                    {
                        parse_fail(p, "unvollstaendiges UTF-16-Ersatzpaar");
                        sb_free(&b);
                        return NULL;
                    }
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                }
                else if (cp >= 0xDC00 && cp <= 0xDFFF)
                {
                    parse_fail(p, "einzelnes UTF-16-Ersatzzeichen");
                    sb_free(&b);
                    return NULL;
                }
                put_utf8(&b, cp);
                break;
            }
            default:
                parse_fail(p, "ungueltige Escape-Folge \\%c", c);
                sb_free(&b);
                return NULL;
        }
    }
    parse_fail(p, "Zeichenkette nicht abgeschlossen");
    sb_free(&b);
    return NULL;
}

static JsonValue *parse_value(Parser *p);

static JsonValue *parse_number(Parser *p)
{
    size_t start = p->pos;
    JsonValue *v;
    char *copy;

    if (p->text[p->pos] == '-')
        p->pos++;
    if (p->pos < p->length && p->text[p->pos] == '0')
    {
        p->pos++;
    }
    else if (p->pos < p->length && isdigit((unsigned char)p->text[p->pos]))
    {
        while (p->pos < p->length && isdigit((unsigned char)p->text[p->pos]))
            p->pos++;
    }
    else
    {
        parse_fail(p, "ungueltige Zahl");
        return NULL;
    }
    if (p->pos < p->length && p->text[p->pos] == '.')
    {
        p->pos++;
        if (p->pos >= p->length || !isdigit((unsigned char)p->text[p->pos]))
        {
            parse_fail(p, "ungueltige Zahl");
            return NULL;
        }
        while (p->pos < p->length && isdigit((unsigned char)p->text[p->pos]))
            p->pos++;
    }
    if (p->pos < p->length && (p->text[p->pos] == 'e' || p->text[p->pos] == 'E'))
    {
        p->pos++;
        if (p->pos < p->length && (p->text[p->pos] == '+' || p->text[p->pos] == '-'))
            p->pos++;
        if (p->pos >= p->length || !isdigit((unsigned char)p->text[p->pos]))
        {
            parse_fail(p, "ungueltige Zahl");
            return NULL;
        }
        while (p->pos < p->length && isdigit((unsigned char)p->text[p->pos]))
            p->pos++;
    }
    copy = xstrndup(p->text + start, p->pos - start);
    v = json_new(JSON_NUMBER);
    v->text = copy;
    v->number = strtod(copy, NULL);
    return v;
}

static JsonValue *parse_container(Parser *p, JsonType type)
{
    JsonValue *v = json_new(type);
    char close = type == JSON_ARRAY ? ']' : '}';

    v->line = p->line;
    if (++p->depth > 256)
    {
        parse_fail(p, "Verschachtelung zu tief");
        json_free(v);
        return NULL;
    }
    p->pos++;
    skip_ws(p);
    if (p->pos < p->length && p->text[p->pos] == close)
    {
        p->pos++;
        p->depth--;
        return v;
    }
    for (;;)
    {
        JsonValue *item;
        char *key = NULL;

        skip_ws(p);
        if (type == JSON_OBJECT)
        {
            if (p->pos >= p->length || p->text[p->pos] != '"')
            {
                parse_fail(p, "Schluessel (Zeichenkette) erwartet");
                break;
            }
            key = parse_string_raw(p);
            if (key == NULL)
                break;
            if (json_get(v, key) != NULL)
            {
                parse_fail(p, "Schluessel \"%s\" doppelt", key);
                free(key);
                break;
            }
            skip_ws(p);
            if (p->pos >= p->length || p->text[p->pos] != ':')
            {
                parse_fail(p, "':' erwartet");
                free(key);
                break;
            }
            p->pos++;
        }
        item = parse_value(p);
        if (item == NULL)
        {
            free(key);
            break;
        }
        if (type == JSON_OBJECT)
        {
            json_set(v, key, item);
            free(key);
        }
        else
        {
            json_append(v, item);
        }
        skip_ws(p);
        if (p->pos < p->length && p->text[p->pos] == ',')
        {
            p->pos++;
            continue;
        }
        if (p->pos < p->length && p->text[p->pos] == close)
        {
            p->pos++;
            p->depth--;
            return v;
        }
        parse_fail(p, "',' oder '%c' erwartet", close);
        break;
    }
    json_free(v);
    return NULL;
}

static JsonValue *parse_value(Parser *p)
{
    JsonValue *v = NULL;
    int line;

    skip_ws(p);
    line = p->line;
    if (p->pos >= p->length)
    {
        parse_fail(p, "unerwartetes Ende");
        return NULL;
    }
    switch (p->text[p->pos])
    {
        case '{': return parse_container(p, JSON_OBJECT);
        case '[': return parse_container(p, JSON_ARRAY);
        case '"':
        {
            char *s = parse_string_raw(p);
            if (s == NULL)
                return NULL;
            v = json_new(JSON_STRING);
            v->text = s;
            break;
        }
        case 't':
        case 'f':
        case 'n':
            if (match_literal(p, "true"))
                v = json_new_bool(true);
            else if (match_literal(p, "false"))
                v = json_new_bool(false);
            else if (match_literal(p, "null"))
                v = json_new(JSON_NULL);
            else
                parse_fail(p, "unbekanntes Literal");
            break;
        default:
            v = parse_number(p);
            break;
    }
    if (v != NULL)
    {
        v->line = line;
    }
    return v;
}

JsonValue *json_parse(const char *text, size_t length, char *error, size_t error_size)
{
    Parser p;
    JsonValue *root;

    memset(&p, 0, sizeof p);
    p.text = text;
    p.length = length;
    p.line = 1;
    p.error = error;
    p.error_size = error_size;
    if (error_size > 0)
        error[0] = '\0';
    /* UTF-8-BOM ueberspringen (Editoren unter Windows schreiben ihn gern). */
    if (length >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0)
        p.pos = 3;
    root = parse_value(&p);
    if (root != NULL)
    {
        skip_ws(&p);
        if (p.pos != p.length)
        {
            parse_fail(&p, "Zeichen nach dem Ende des JSON-Werts");
            json_free(root);
            root = NULL;
        }
    }
    return root;
}

/* ---- Schreiben ----------------------------------------------------------- */

static void write_string(FILE *out, const char *s)
{
    fputc('"', out);
    for (; *s != '\0'; s++)
    {
        unsigned char c = (unsigned char)*s;
        switch (c)
        {
            case '"': fputs("\\\"", out); break;
            case '\\': fputs("\\\\", out); break;
            case '\n': fputs("\\n", out); break;
            case '\r': fputs("\\r", out); break;
            case '\t': fputs("\\t", out); break;
            case '\b': fputs("\\b", out); break;
            case '\f': fputs("\\f", out); break;
            default:
                if (c < 0x20)
                    fprintf(out, "\\u%04x", (unsigned)c);
                else
                    fputc((int)c, out);
        }
    }
    fputc('"', out);
}

static void indent(FILE *out, int level)
{
    int i;
    for (i = 0; i < level; i++)
        fputs("  ", out);
}

static bool is_scalar_array(const JsonValue *v)
{
    size_t i;
    for (i = 0; i < v->count; i++)
    {
        if (v->items[i]->type == JSON_ARRAY || v->items[i]->type == JSON_OBJECT)
            return false;
    }
    return true;
}

static void write_value(FILE *out, const JsonValue *v, int level)
{
    size_t i;

    switch (v->type)
    {
        case JSON_NULL: fputs("null", out); break;
        case JSON_BOOL: fputs(v->boolean ? "true" : "false", out); break;
        case JSON_NUMBER: fputs(v->text != NULL ? v->text : "0", out); break;
        case JSON_STRING: write_string(out, v->text); break;
        case JSON_ARRAY:
            if (v->count == 0)
            {
                fputs("[]", out);
                break;
            }
            if (is_scalar_array(v) && v->count <= 8)
            {
                fputc('[', out);
                for (i = 0; i < v->count; i++)
                {
                    if (i > 0)
                        fputs(", ", out);
                    write_value(out, v->items[i], level);
                }
                fputc(']', out);
                break;
            }
            fputs("[\n", out);
            for (i = 0; i < v->count; i++)
            {
                indent(out, level + 1);
                write_value(out, v->items[i], level + 1);
                fputs(i + 1 < v->count ? ",\n" : "\n", out);
            }
            indent(out, level);
            fputc(']', out);
            break;
        case JSON_OBJECT:
            if (v->count == 0)
            {
                fputs("{}", out);
                break;
            }
            fputs("{\n", out);
            for (i = 0; i < v->count; i++)
            {
                indent(out, level + 1);
                write_string(out, v->keys[i]);
                fputs(": ", out);
                write_value(out, v->items[i], level + 1);
                fputs(i + 1 < v->count ? ",\n" : "\n", out);
            }
            indent(out, level);
            fputc('}', out);
            break;
    }
}

void json_write(FILE *out, const JsonValue *value)
{
    write_value(out, value, 0);
    fputc('\n', out);
}
