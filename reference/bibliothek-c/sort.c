#include "sort.h"
#include <stdlib.h>

void BubbleSort(int array[], int size)
{
    for(int i = 0; i < size; i++)
    {
        for(int j = 0; j < size - 1 - i; j++)
        {
            if(array[j] > array[j + 1])
            {
                int temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
            }
        }
    }
}

void SelectionSort(int array[], int size)
{
    for(int i = 0; i < size; i++)
    {
        int minIndex = i;

        for(int j = i + 1; j < size; j++)
        {
            if(array[j] < array[minIndex])
            {
                minIndex = j;
            }
        }

        int temp = array[i];
        array[i] = array[minIndex];
        array[minIndex] = temp;
    }
}

void InsertionSort(int array[], int size)
{
    for(int i = 1; i < size; i++)
    {
        int key = array[i];
        int j = i - 1;

        while(j >= 0 && array[j] > key)
        {
            array[j + 1] = array[j];
            j--;
        }

        array[j + 1] = key;
    }
}

int Partition(int array[], int low, int high)
{
    int pivot = array[high];
    int i = low - 1;

    for(int j = low; j < high; j++)
    {
        if(array[j] < pivot)
        {
            i++;

            int temp = array[i];
            array[i] = array[j];
            array[j] = temp;
        }
    }

    int temp = array[i + 1];
    array[i + 1] = array[high];
    array[high] = temp;

    return i + 1;
}

void QuickSort(int array[], int low, int high)
{
    if(low < high)
    {
        int pivotIndex = Partition(array, low, high);

        QuickSort(array, low, pivotIndex - 1);
        QuickSort(array, pivotIndex + 1, high);
    }
}


void Merge(int array[], int left, int middle, int right)
{
    int size = right - left + 1;

    int *temp = malloc(size * sizeof(int));

    if(temp == NULL)
    {
        return;
    }

    int i = left;
    int j = middle + 1;
    int k = 0;

    while(i <= middle && j <= right)
    {
        if(array[i] <= array[j])
        {
            temp[k] = array[i];
            i++;
        }
        else
        {
            temp[k] = array[j];
            j++;
        }

        k++;
    }

    while(i <= middle)
    {
        temp[k] = array[i];
        i++;
        k++;
    }

    while(j <= right)
    {
        temp[k] = array[j];
        j++;
        k++;
    }

    for(int x = 0; x < size; x++)
    {
        array[left + x] = temp[x];
    }

    free(temp);
}


void MergeSort(int array[], int left, int right)
{
    if(left < right)
    {
        int middle = left + (right - left) / 2;

        MergeSort(array, left, middle);
        MergeSort(array, middle + 1, right);

        Merge(array, left, middle, right);
    }
}

bool IsSorted(int array[], int size)
{
    if(size <= 1)
    {
        return true;
    }

    for(int i = 0; i < size - 1; i++)
    {
        if(array[i] > array[i + 1])
        {
            return false;
        }
    }

    return true;
}


void Heapify(int array[], int size, int root)
{
    int largest = root;

    int left = 2 * root + 1;
    int right = 2 * root + 2;

    if(left < size && array[left] > array[largest])
    {
        largest = left;
    }

    if(right < size && array[right] > array[largest])
    {
        largest = right;
    }

    if(largest != root)
    {
        int temp = array[root];
        array[root] = array[largest];
        array[largest] = temp;

        Heapify(array, size, largest);
    }
}


void HeapSort(int array[], int size)
{
    for(int i = size / 2 - 1; i >= 0; i--)
    {
        Heapify(array, size, i);
    }

    for(int i = size - 1; i > 0; i--)
    {
        int temp = array[0];
        array[0] = array[i];
        array[i] = temp;

        Heapify(array, i, 0);
    }
}

void CountingSort(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    int max = array[0];

    for(int i = 1; i < size; i++)
    {
        if(array[i] > max)
        {
            max = array[i];
        }
    }

    int *count = calloc(max + 1, sizeof(int));

    if(count == NULL)
    {
        return;
    }

    for(int i = 0; i < size; i++)
    {
        count[array[i]]++;
    }

    int index = 0;

    for(int value = 0; value <= max; value++)
    {
        while(count[value] > 0)
        {
            array[index] = value;
            index++;
            count[value]--;
        }
    }

    free(count);
}

static void RadixCountSort(int array[], int size, int exp)
{
    int *output = malloc(size * sizeof(int));

    if(output == NULL)
    {
        return;
    }

    int count[10] = {0};

    for(int i = 0; i < size; i++)
    {
        int digit = (array[i] / exp) % 10;
        count[digit]++;
    }

    for(int i = 1; i < 10; i++)
    {
        count[i] += count[i - 1];
    }

    for(int i = size - 1; i >= 0; i--)
    {
        int digit = (array[i] / exp) % 10;

        output[count[digit] - 1] = array[i];
        count[digit]--;
    }

    for(int i = 0; i < size; i++)
    {
        array[i] = output[i];
    }

    free(output);
}


void RadixSort(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    int max = array[0];

    for(int i = 1; i < size; i++)
    {
        if(array[i] > max)
        {
            max = array[i];
        }
    }

    for(int exp = 1; max / exp > 0; )
    {
        RadixCountSort(array, size, exp);

        if(exp > max / 10)
        {
            break;
        }

        exp *= 10;
    }
}

static void BucketInsertionSort(int array[], int size)
{
    for(int i = 1; i < size; i++)
    {
        int key = array[i];
        int j = i - 1;

        while(j >= 0 && array[j] > key)
        {
            array[j + 1] = array[j];
            j--;
        }

        array[j + 1] = key;
    }
}


void BucketSort(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    int min = array[0];
    int max = array[0];

    for(int i = 1; i < size; i++)
    {
        if(array[i] < min)
        {
            min = array[i];
        }

        if(array[i] > max)
        {
            max = array[i];
        }
    }

    if(min == max)
    {
        return;
    }

    int bucketCount = size;

    int **buckets = calloc(bucketCount, sizeof(int *));
    int *bucketSizes = calloc(bucketCount, sizeof(int));
    int *bucketCapacities = calloc(bucketCount, sizeof(int));

    if(buckets == NULL || bucketSizes == NULL || bucketCapacities == NULL)
    {
        free(buckets);
        free(bucketSizes);
        free(bucketCapacities);
        return;
    }

    long long range = (long long)max - min;

    for(int i = 0; i < size; i++)
    {
        int bucketIndex =
            (int)(((long long)array[i] - min) * bucketCount / (range + 1));

        if(bucketCapacities[bucketIndex] == 0)
        {
            bucketCapacities[bucketIndex] = 4;

            buckets[bucketIndex] =
                malloc(bucketCapacities[bucketIndex] * sizeof(int));
        }

        if(buckets[bucketIndex] == NULL)
        {
            for(int j = 0; j < bucketCount; j++)
            {
                free(buckets[j]);
            }

            free(buckets);
            free(bucketSizes);
            free(bucketCapacities);
            return;
        }

        if(bucketSizes[bucketIndex] >= bucketCapacities[bucketIndex])
        {
            int newCapacity = bucketCapacities[bucketIndex] * 2;

            int *temp =
                realloc(buckets[bucketIndex],
                        newCapacity * sizeof(int));

            if(temp == NULL)
            {
                for(int j = 0; j < bucketCount; j++)
                {
                    free(buckets[j]);
                }

                free(buckets);
                free(bucketSizes);
                free(bucketCapacities);
                return;
            }

            buckets[bucketIndex] = temp;
            bucketCapacities[bucketIndex] = newCapacity;
        }

        buckets[bucketIndex][bucketSizes[bucketIndex]] = array[i];
        bucketSizes[bucketIndex]++;
    }

    int index = 0;

    for(int i = 0; i < bucketCount; i++)
    {
        BucketInsertionSort(buckets[i], bucketSizes[i]);

        for(int j = 0; j < bucketSizes[i]; j++)
        {
            array[index] = buckets[i][j];
            index++;
        }
    }

    for(int i = 0; i < bucketCount; i++)
    {
        free(buckets[i]);
    }

    free(buckets);
    free(bucketSizes);
    free(bucketCapacities);
}

void ShellSort(int array[], int size)
{
    for(int gap = size / 2; gap > 0; gap /= 2)
    {
        for(int i = gap; i < size; i++)
        {
            int temp = array[i];
            int j = i;

            while(j >= gap && array[j - gap] > temp)
            {
                array[j] = array[j - gap];
                j -= gap;
            }

            array[j] = temp;
        }
    }
}

#define TIM_RUN 32

static void TimInsertionSort(int array[], int left, int right)
{
    for(int i = left + 1; i <= right; i++)
    {
        int key = array[i];
        int j = i - 1;

        while(j >= left && array[j] > key)
        {
            array[j + 1] = array[j];
            j--;
        }

        array[j + 1] = key;
    }
}


static void TimMerge(int array[], int left, int middle, int right)
{
    int size = right - left + 1;

    int *temp = malloc(size * sizeof(int));

    if(temp == NULL)
    {
        return;
    }

    int i = left;
    int j = middle + 1;
    int k = 0;

    while(i <= middle && j <= right)
    {
        if(array[i] <= array[j])
        {
            temp[k] = array[i];
            i++;
        }
        else
        {
            temp[k] = array[j];
            j++;
        }

        k++;
    }

    while(i <= middle)
    {
        temp[k] = array[i];
        i++;
        k++;
    }

    while(j <= right)
    {
        temp[k] = array[j];
        j++;
        k++;
    }

    for(int x = 0; x < size; x++)
    {
        array[left + x] = temp[x];
    }

    free(temp);
}


void TimSort(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    for(int left = 0; left < size; left += TIM_RUN)
    {
        int right = left + TIM_RUN - 1;

        if(right >= size)
        {
            right = size - 1;
        }

        TimInsertionSort(array, left, right);
    }

    for(int runSize = TIM_RUN; runSize < size; runSize *= 2)
    {
        for(int left = 0; left < size; left += 2 * runSize)
        {
            int middle = left + runSize - 1;
            int right = left + 2 * runSize - 1;

            if(middle >= size - 1)
            {
                continue;
            }

            if(right >= size)
            {
                right = size - 1;
            }

            TimMerge(array, left, middle, right);
        }

        if(runSize > size / 2)
        {
            break;
        }
    }
}

static void IntroInsertionSort(int array[], int left, int right)
{
    for(int i = left + 1; i <= right; i++)
    {
        int key = array[i];
        int j = i - 1;

        while(j >= left && array[j] > key)
        {
            array[j + 1] = array[j];
            j--;
        }

        array[j + 1] = key;
    }
}


static void IntroHeapify(int array[], int start, int heapSize, int root)
{
    int largest = root;

    while(1)
    {
        int left = 2 * largest + 1;
        int right = 2 * largest + 2;
        int newLargest = largest;

        if(left < heapSize &&
           array[start + left] > array[start + newLargest])
        {
            newLargest = left;
        }

        if(right < heapSize &&
           array[start + right] > array[start + newLargest])
        {
            newLargest = right;
        }

        if(newLargest == largest)
        {
            break;
        }

        int temp = array[start + largest];
        array[start + largest] = array[start + newLargest];
        array[start + newLargest] = temp;

        largest = newLargest;
    }
}


static void IntroHeapSort(int array[], int left, int right)
{
    int size = right - left + 1;

    for(int i = size / 2 - 1; i >= 0; i--)
    {
        IntroHeapify(array, left, size, i);
    }

    for(int i = size - 1; i > 0; i--)
    {
        int temp = array[left];
        array[left] = array[left + i];
        array[left + i] = temp;

        IntroHeapify(array, left, i, 0);
    }
}


static int IntroPartition(int array[], int left, int right)
{
    int pivot = array[right];
    int i = left - 1;

    for(int j = left; j < right; j++)
    {
        if(array[j] < pivot)
        {
            i++;

            int temp = array[i];
            array[i] = array[j];
            array[j] = temp;
        }
    }

    int temp = array[i + 1];
    array[i + 1] = array[right];
    array[right] = temp;

    return i + 1;
}


static void IntroSortRange(int array[],
                           int left,
                           int right,
                           int depthLimit)
{
    int size = right - left + 1;

    if(size <= 1)
    {
        return;
    }

    if(size <= 16)
    {
        IntroInsertionSort(array, left, right);
        return;
    }

    if(depthLimit == 0)
    {
        IntroHeapSort(array, left, right);
        return;
    }

    int pivotIndex = IntroPartition(array, left, right);

    IntroSortRange(array,
                   left,
                   pivotIndex - 1,
                   depthLimit - 1);

    IntroSortRange(array,
                   pivotIndex + 1,
                   right,
                   depthLimit - 1);
}


void IntroSort(int array[], int size)
{
    if(size <= 1)
    {
        return;
    }

    int depthLimit = 0;
    int n = size;

    while(n > 1)
    {
        n /= 2;
        depthLimit++;
    }

    depthLimit *= 2;

    IntroSortRange(array, 0, size - 1, depthLimit);
}

