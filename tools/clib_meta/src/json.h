/*
 * Kleiner JSON-Leser und -Schreiber fuer clib_meta (RFC 8259, UTF-8).
 * Objekte behalten die Reihenfolge ihrer Schluessel, damit erzeugte Dateien
 * stabil und vergleichbar bleiben. Jeder Wert kennt seine Zeile in der Quelle.
 */
#ifndef CLIB_META_JSON_H
#define CLIB_META_JSON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef enum JsonType
{
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;

struct JsonValue
{
    JsonType type;
    int line;           /* Zeile in der Quelldatei (1-basiert), 0 fuer erzeugte Werte */
    bool boolean;
    double number;
    char *text;         /* JSON_STRING: Inhalt; JSON_NUMBER: Originalschreibweise */
    size_t count;       /* Anzahl Elemente bzw. Schluessel */
    size_t capacity;
    JsonValue **items;  /* JSON_ARRAY: Elemente; JSON_OBJECT: Werte */
    char **keys;        /* JSON_OBJECT: Schluessel */
};

/* Liest Text; bei Fehler NULL und Meldung in error (mit Zeile). */
JsonValue *json_parse(const char *text, size_t length, char *error, size_t error_size);
void json_free(JsonValue *value);

/* Zugriff */
JsonValue *json_get(const JsonValue *object, const char *key);
const char *json_get_string(const JsonValue *object, const char *key);
bool json_is_integer(const JsonValue *value);

/* Erzeugen */
JsonValue *json_new(JsonType type);
JsonValue *json_new_string(const char *text);
JsonValue *json_new_number(double number);
JsonValue *json_new_int(long long number);
JsonValue *json_new_bool(bool value);
JsonValue *json_clone(const JsonValue *value);
void json_append(JsonValue *array, JsonValue *item);
void json_set(JsonValue *object, const char *key, JsonValue *value);

/* Schreiben mit 2 Leerzeichen Einrueckung und abschliessendem Zeilenumbruch. */
void json_write(FILE *out, const JsonValue *value);

#endif
