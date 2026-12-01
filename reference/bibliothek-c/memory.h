#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>


// Speicher mit einem Wert füllen
void SetMemory(void *ptr, int size, int value);


// Speicher auf 0 setzen
void ZeroMemory(void *ptr, int size);


// Speicherbereich kopieren
void CopyMemory(void *source, void *destination, int size);


// Zwei Speicherbereiche vergleichen
bool CompareMemory(void *ptr1, void *ptr2, int size);


// Speicherbereich mit einem bestimmten Byte-Wert füllen
void FillMemory(void *ptr, int size, unsigned char value);


// Dynamischen Speicher reservieren
void *AllocateMemory(int size);


// Dynamischen Speicher reservieren und mit 0 initialisieren
void *AllocateZeroMemory(int count, int size);


// Bereits reservierten Speicher vergrößern/verkleinern
void *ResizeMemory(void *ptr, int newSize);


// Dynamischen Speicher freigeben
void FreeMemory(void *ptr);


#endif