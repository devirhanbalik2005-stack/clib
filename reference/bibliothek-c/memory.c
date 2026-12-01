#include "memory.h"
#include <stdlib.h>

void SetMemory(void *ptr, int size, int value)
{
    unsigned char *memory = ptr;

    for(int i = 0; i < size; i++)
    {
        memory[i] = value;   
    }
}


void CopyMemory(void *source, void *destination, int size)
{
    unsigned char *dest = destination;
    unsigned char *src = source;

    for(int i = 0; i < size; i++)
    {
        dest[i] = src[i];
    }
}

bool CompareMemory(void *ptr1, void *ptr2, int size)
{
    unsigned char *memory1 = ptr1;
    unsigned char *memory2 = ptr2;

    for(int i = 0; i < size; i++)
    {
        if(memory1[i] != memory2[i])
        {
            return false;
        }
    }

    return true;
}

void ZeroMemory(void *ptr, int size)
{
    SetMemory(ptr, size, 0);
}

void FillMemory(void *ptr, int size, unsigned char value)
{
    unsigned char *memory = ptr;

    for (int i = 0; i < size; i++)
    {
        memory[i] = value;
    }
    
}


void *AllocateMemory(int size)
{
    void *memory = malloc(size);

    if (memory == NULL)
    {
        return NULL;
    }

    return memory;
}

void FreeMemory(void *ptr)
{
    free(ptr);
}

void *AllocateZeroMemory(int count, int size)
{
    void *memory = calloc(count, size);

    if(memory == NULL)
    {
        return NULL;
    }

    return memory;
}

void *ResizeMemory(void *ptr, int newSize)
{
    void *memory = realloc(ptr, newSize);

    if(memory == NULL)
    {
        return NULL;
    }

    return memory;
}

