/**
 * @file status.h
 * @brief Gemeinsamer Fehler- und Statustyp aller clib-Bibliotheken.
 *
 * Nummern sind fest und werden nie neu vergeben:
 * 0 Erfolg, 1-49 allgemein, 50-79 Ein-/Ausgabe, 100-149 database.
 * Neue Codes kommen nur durch Erweitern hinzu (CHANGELOG-Eintrag).
 */
#ifndef CLIB_CORE_STATUS_H
#define CLIB_CORE_STATUS_H

#include "clib/core/export.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Ergebnis einer clib-Funktion, die scheitern kann. */
typedef enum ClibStatus
{
    CLIB_OK = 0,                    /**< Erfolg */

    /* 1-49: allgemein */
    CLIB_ERR_NULL_ARG = 1,          /**< Pflichtzeiger ist NULL */
    CLIB_ERR_INVALID_ARG = 2,       /**< Wert ausserhalb des erlaubten Bereichs */
    CLIB_ERR_OUT_OF_RANGE = 3,      /**< Index ausserhalb */
    CLIB_ERR_NO_MEMORY = 4,         /**< Speicher nicht verfuegbar */
    CLIB_ERR_OVERFLOW = 5,          /**< Groessen- oder Rechenueberlauf */
    CLIB_ERR_NOT_FOUND = 6,         /**< Gesuchtes Element existiert nicht */
    CLIB_ERR_EMPTY = 7,             /**< Eingabe oder Container ist leer */
    CLIB_ERR_FULL = 8,              /**< Kapazitaet erschoepft */
    CLIB_ERR_UNSUPPORTED = 9,       /**< Eingabe wird nicht unterstuetzt */
    CLIB_ERR_STATE = 10,            /**< Aufruf im falschen Zustand */
    CLIB_ERR_BUFFER_TOO_SMALL = 11, /**< Puffer des Aufrufers zu klein */

    /* 50-79: Ein-/Ausgabe */
    CLIB_ERR_IO = 50,               /**< Lesen oder Schreiben fehlgeschlagen */
    CLIB_ERR_FORMAT = 51,           /**< Datei beschaedigt oder fremdes Format */
    CLIB_ERR_VERSION = 52,          /**< Dateiformat zu neu */

    /* 100-149: database */
    CLIB_ERR_DB_SCHEMA = 100,       /**< Schema ungueltig oder unbekannt */
    CLIB_ERR_DB_TYPE = 101,         /**< Wert passt nicht zum Spaltentyp */
    CLIB_ERR_DB_NOT_NULL = 102,     /**< NULL in NOT-NULL-Spalte */
    CLIB_ERR_DB_DUPLICATE = 103,    /**< Schluessel bereits vorhanden */
    CLIB_ERR_DB_FOREIGN_KEY = 104,  /**< Fremdschluessel verletzt */
    CLIB_ERR_DB_QUERY = 105         /**< Abfrage ungueltig */
} ClibStatus;

/**
 * @brief    Liefert den Namen eines Statuscodes, z. B. "CLIB_ERR_NO_MEMORY".
 * @param[in] status  Beliebiger Wert; unbekannte Werte sind erlaubt.
 * @return   Name als statische Zeichenkette; "CLIB_STATUS_UNKNOWN" fuer
 *           unbekannte Werte. Nie NULL.
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API const char *Clib_StatusName(ClibStatus status);

/**
 * @brief    Liefert eine kurze deutsche Beschreibung eines Statuscodes.
 * @param[in] status  Beliebiger Wert; unbekannte Werte sind erlaubt.
 * @return   Text als statische Zeichenkette (ASCII, Umlaute umschrieben);
 *           "Unbekannter Statuscode" fuer unbekannte Werte. Nie NULL.
 * @ownership none
 * @complexity O(1)
 * @since    0.1.0
 */
CLIB_CORE_API const char *Clib_StatusMessage(ClibStatus status);

#ifdef __cplusplus
}
#endif

#endif /* CLIB_CORE_STATUS_H */
