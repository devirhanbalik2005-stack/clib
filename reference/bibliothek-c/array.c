#include "array.h"


void Fill(int array[], int size, int value)
{
    for(int i = 0; i < size; i++)
    {
        array[i] = value;
    }
}


void Copy(int source[], int destination[], int size)
{
    for(int i = 0; i < size; i++)
    {
        destination[i] = source[i];
    }
}


void Swap(int array[], int index1, int index2)
{
    int temp = array[index1];

    array[index1] = array[index2];

    array[index2] = temp;
}


void Reverse(int array[], int size)
{
    for(int i = 0; i < size / 2; i++)
    {
        Swap(array, i, size - 1 - i);
    }
}


bool Contains(int array[], int size, int value)
{
    for(int i = 0; i < size; i++)
    {
        if(array[i] == value)
        {
            return true;
        }
    }

    return false;
}


int Count(int array[], int size, int value)
{
    int count = 0;

    for(int i = 0; i < size; i++)
    {
        if(array[i] == value)
        {
            count++;
        }
    }

    return count;
}


int IndexOf(int array[], int size, int value)
{
    for(int i = 0; i < size; i++)
    {
        if(array[i] == value)
        {
            return i;
        }
    }

    return -1;
}


void InsertAt(int array[], int size, int index, int value)
{
    if(index < 0 || index > size)
    {
        return;
    }

    for(int i = size; i > index; i--)
    {
        array[i] = array[i - 1];
    }

    array[index] = value;
}


void RemoveAt(int array[], int size, int index)
{
    if(index < 0 || index >= size)
    {
        return;
    }

    for(int i = index; i < size - 1; i++)
    {
        array[i] = array[i + 1];
    }
}


void CopyRange(int source[], int destination[], int start, int end)
{
    int j = 0;

    for(int i = start; i <= end; i++)
    {
        destination[j] = source[i];

        j++;
    }
}


void ReverseRange(int array[], int start, int end)
{
    while(start < end)
    {
        Swap(array, start, end);

        start++;
        end--;
    }
}


void RotateLeft(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    int temp = array[0];

    for(int i = 0; i < size - 1; i++)
    {
        array[i] = array[i + 1];
    }

    array[size - 1] = temp;
}


void RotateRight(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    int temp = array[size - 1];

    for(int i = size - 1; i > 0; i--)
    {
        array[i] = array[i - 1];
    }

    array[0] = temp;
}

