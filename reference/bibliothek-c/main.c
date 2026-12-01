
#include <stdio.h>
#include "data_structures.h"

int main(void)
{
    HashTable table;
    int value;

    printf("=== HashTable Test ===\n\n");

    /* 1. HashTable initialisieren */
    if (!HashTable_Init(&table, 2))
    {
        printf("Fehler: Initialisierung fehlgeschlagen.\n");
        return 1;
    }

    printf("HashTable erfolgreich initialisiert.\n");
    printf("Kapazitaet: %d\n\n", table.capacity);

    /* 2. Zwei Eintraege einfuegen */
    if (HashTable_Insert(&table, 123, 42))
    {
        printf("Schluessel 123 eingefuegt: Wert 42\n");
    }
    else
    {
        printf("Fehler beim Einfuegen von 123.\n");
    }

    if (HashTable_Insert(&table, 153, 78))
    {
        printf("Schluessel 153 eingefuegt: Wert 78\n");
    }
    else
    {
        printf("Fehler beim Einfuegen von 153.\n");
    }

    printf("Anzahl Eintraege: %d\n\n", table.count);

    /* 3. Werte abrufen */
    if (HashTable_Get(&table, 123, &value))
    {
        printf("Schluessel 123: %d\n", value);
    }
    else
    {
        printf("Schluessel 123 nicht gefunden.\n");
    }

    if (HashTable_Get(&table, 153, &value))
    {
        printf("Schluessel 153: %d\n", value);
    }
    else
    {
        printf("Schluessel 153 nicht gefunden.\n");
    }

    /* 4. Vorhandenen Schluessel aktualisieren,
          obwohl die Tabelle voll ist */
    printf("\n=== Aktualisierung testen ===\n");

    if (HashTable_Insert(&table, 123, 99))
    {
        printf("Wert von Schluessel 123 aktualisiert.\n");
    }
    else
    {
        printf("Fehler beim Aktualisieren.\n");
    }

    if (HashTable_Get(&table, 123, &value))
    {
        printf("Neuer Wert von 123: %d\n", value);
    }

    printf("Anzahl Eintraege: %d\n", table.count);

    /* 5. Neuen Schluessel bei voller Tabelle einfuegen */
    printf("\n=== Volle Tabelle testen ===\n");

    if (HashTable_Insert(&table, 200, 55))
    {
        printf("Schluessel 200 eingefuegt.\n");
    }
    else
    {
        printf("Schluessel 200 nicht eingefuegt: Tabelle voll.\n");
    }

    /* 6. Schluessel 123 entfernen */
    printf("\n=== Entfernen testen ===\n");

    if (HashTable_Remove(&table, 123))
    {
        printf("Schluessel 123 erfolgreich entfernt.\n");
    }
    else
    {
        printf("Schluessel 123 konnte nicht entfernt werden.\n");
    }

    printf("123 vorhanden: %s\n",
           HashTable_Contains(&table, 123) ? "Ja" : "Nein");

    /* 7. Pruefen, ob die Kollision weiterhin funktioniert */
    if (HashTable_Get(&table, 153, &value))
    {
        printf("Schluessel 153 nach dem Entfernen: %d\n", value);
    }
    else
    {
        printf("FEHLER: Schluessel 153 nicht gefunden.\n");
    }

    printf("Anzahl Eintraege: %d\n", table.count);

    /* 8. Tabelle leeren */
    printf("\n=== Clear testen ===\n");

    HashTable_Clear(&table);

    printf("Anzahl nach Clear: %d\n", table.count);
    printf("153 vorhanden: %s\n",
           HashTable_Contains(&table, 153) ? "Ja" : "Nein");

    /* 9. Speicher freigeben */
    HashTable_Free(&table);

    printf("\nHashTable-Speicher freigegeben.\n");
    printf("Test beendet.\n");

    return 0;
}
