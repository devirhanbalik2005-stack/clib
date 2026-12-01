#ifndef ARRAY_H
#define ARRAY_H

#include <stdbool.h>

void Fill(int array[], int size, int value);

void Copy(int source[], int destination[], int size);

void Swap(int array[], int index1, int index2);

void Reverse(int array[], int size);

bool Contains(int array[], int size, int value);

int Count(int array[], int size, int value);

int IndexOf(int array[], int size, int value);

void InsertAt(int array[], int size, int index, int value);

void RemoveAt(int array[], int size, int index);

void CopyRange(int source[], int destination[], int start, int end);

void ReverseRange(int array[], int start, int end);

void RotateLeft(int array[], int size);

void RotateRight(int array[], int size);

#endif