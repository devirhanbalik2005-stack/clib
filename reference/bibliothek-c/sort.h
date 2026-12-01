#ifndef SORT_H
#define SORT_H

#include <stdbool.h>

void BubbleSort(int array[], int size);
void SelectionSort(int array[], int size);
void InsertionSort(int array[], int size);
void QuickSort(int array[], int low, int high);
void MergeSort(int array[], int left, int right);
void HeapSort(int array[], int size);
void CountingSort(int array[], int size);
void RadixSort(int array[], int size);
void BucketSort(int array[], int size);
void ShellSort(int array[], int size);
void TimSort(int array[], int size);
void IntroSort(int array[], int size);


bool IsSorted(int array[], int size);

#endif