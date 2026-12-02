/*
 * Beispiel: Statuscodes ausgeben, Groessen sicher berechnen, Version pruefen.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "clib/core.h"

int main(void)
{
    size_t bytes = 0;
    size_t total = 0;
    ClibStatus status;

    /* Statuscodes lesbar machen. */
    printf("%s: %s\n", Clib_StatusName(CLIB_ERR_OVERFLOW), Clib_StatusMessage(CLIB_ERR_OVERFLOW));

    /* Speicherbedarf fuer 1000 Elemente zu je 24 Bytes plus 16 Bytes Kopf. */
    status = Clib_MulSize(1000, 24, &bytes);
    if (status == CLIB_OK)
    {
        status = Clib_AddSize(bytes, 16, &total);
    }
    if (status != CLIB_OK || total != 24016)
    {
        return 1;
    }
    printf("Bedarf: %zu Bytes\n", total);

    /* Ueberlauf wird gemeldet, statt still falsch zu rechnen. */
    if (Clib_MulSize(SIZE_MAX, 2, &bytes) != CLIB_ERR_OVERFLOW)
    {
        return 1;
    }

    /* Header und gelinkte Bibliothek passen zusammen. */
    printf("clib core %s\n", Clib_GetVersion());
    if (strcmp(Clib_GetVersion(), CLIB_CORE_VERSION_STRING) != 0 ||
        Clib_GetVersionNumber() != CLIB_CORE_VERSION_NUMBER)
    {
        return 1;
    }
    return 0;
}
