#include "clib/core/status.h"

#include <stddef.h>

typedef struct ClibStatusInfo
{
    ClibStatus status;
    const char *name;
    const char *message;
} ClibStatusInfo;

/* Texte in ASCII (Umlaute umschrieben), damit sie auf jeder Konsole lesbar sind. */
static const ClibStatusInfo clib_status_table[] = {
    {CLIB_OK, "CLIB_OK", "Erfolg"},
    {CLIB_ERR_NULL_ARG, "CLIB_ERR_NULL_ARG", "Pflichtzeiger ist NULL"},
    {CLIB_ERR_INVALID_ARG, "CLIB_ERR_INVALID_ARG", "Ungueltiges Argument"},
    {CLIB_ERR_OUT_OF_RANGE, "CLIB_ERR_OUT_OF_RANGE", "Index ausserhalb des gueltigen Bereichs"},
    {CLIB_ERR_NO_MEMORY, "CLIB_ERR_NO_MEMORY", "Speicher nicht verfuegbar"},
    {CLIB_ERR_OVERFLOW, "CLIB_ERR_OVERFLOW", "Groessen- oder Rechenueberlauf"},
    {CLIB_ERR_NOT_FOUND, "CLIB_ERR_NOT_FOUND", "Element nicht gefunden"},
    {CLIB_ERR_EMPTY, "CLIB_ERR_EMPTY", "Eingabe oder Container ist leer"},
    {CLIB_ERR_FULL, "CLIB_ERR_FULL", "Kapazitaet erschoepft"},
    {CLIB_ERR_UNSUPPORTED, "CLIB_ERR_UNSUPPORTED", "Eingabe wird nicht unterstuetzt"},
    {CLIB_ERR_STATE, "CLIB_ERR_STATE", "Aufruf im falschen Zustand"},
    {CLIB_ERR_BUFFER_TOO_SMALL, "CLIB_ERR_BUFFER_TOO_SMALL", "Puffer zu klein"},
    {CLIB_ERR_IO, "CLIB_ERR_IO", "Ein-/Ausgabefehler"},
    {CLIB_ERR_FORMAT, "CLIB_ERR_FORMAT", "Datei beschaedigt oder fremdes Format"},
    {CLIB_ERR_VERSION, "CLIB_ERR_VERSION", "Dateiformat zu neu"},
    {CLIB_ERR_DB_SCHEMA, "CLIB_ERR_DB_SCHEMA", "Schema ungueltig oder unbekannt"},
    {CLIB_ERR_DB_TYPE, "CLIB_ERR_DB_TYPE", "Wert passt nicht zum Spaltentyp"},
    {CLIB_ERR_DB_NOT_NULL, "CLIB_ERR_DB_NOT_NULL", "NULL in einer NOT-NULL-Spalte"},
    {CLIB_ERR_DB_DUPLICATE, "CLIB_ERR_DB_DUPLICATE", "Schluessel bereits vorhanden"},
    {CLIB_ERR_DB_FOREIGN_KEY, "CLIB_ERR_DB_FOREIGN_KEY", "Fremdschluessel verletzt"},
    {CLIB_ERR_DB_QUERY, "CLIB_ERR_DB_QUERY", "Abfrage ungueltig"},
};

static const ClibStatusInfo *clib_status_find(ClibStatus status)
{
    size_t i;

    for (i = 0; i < sizeof clib_status_table / sizeof clib_status_table[0]; i++)
    {
        if (clib_status_table[i].status == status)
        {
            return &clib_status_table[i];
        }
    }
    return NULL;
}

const char *Clib_StatusName(ClibStatus status)
{
    const ClibStatusInfo *info = clib_status_find(status);
    return info != NULL ? info->name : "CLIB_STATUS_UNKNOWN";
}

const char *Clib_StatusMessage(ClibStatus status)
{
    const ClibStatusInfo *info = clib_status_find(status);
    return info != NULL ? info->message : "Unbekannter Statuscode";
}
