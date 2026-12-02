#include <stdlib.h>

/* "malloc(" in Kommentaren und Zeichenketten zaehlt nicht: */
static const char *text = "free(x)";

void *fixture_bad(void);
void *fixture_bad(void)
{
    (void)text;
    return malloc(4);
}
