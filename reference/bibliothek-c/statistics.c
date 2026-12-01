#include "statistics.h"
#include <math.h>
#include <stdbool.h>


int Sum(int array[], int size)
{
    if(size <= 0)
    {
        return 0;
    }

    int sum = 0;

    for(int i = 0; i < size; i++)
    {
        sum += array[i];
    }

    return sum;
}


double Mean(int array[], int size)
{
    if(size <= 0)
    {
        return 0.0;
    }

    return (double)Sum(array, size) / size;
}


double Median(int array[], int size)
{
    if(size <= 0)
    {
        return 0.0;
    }


    // Array muss sortiert sein

    if(size % 2 != 0)
    {
        return (double)array[size / 2];
    }


    return (array[(size / 2) - 1] + array[size / 2]) / 2.0;
}


int Min(int array[], int size)
{
    if(size <= 0)
    {
        return 0;
    }


    int min = array[0];


    for(int i = 1; i < size; i++)
    {
        if(array[i] < min)
        {
            min = array[i];
        }
    }


    return min;
}


int Max(int array[], int size)
{
    if(size <= 0)
    {
        return 0;
    }


    int max = array[0];


    for(int i = 1; i < size; i++)
    {
        if(array[i] > max)
        {
            max = array[i];
        }
    }


    return max;
}


int Range(int array[], int size)
{
    if(size <= 0)
    {
        return 0;
    }


    return Max(array, size) - Min(array, size);
}


double Variance(int array[], int size)
{
    if(size <= 0)
    {
        return 0.0;
    }


    double mean = Mean(array, size);
    double variance = 0.0;


    for(int i = 0; i < size; i++)
    {
        double abstand = array[i] - mean;

        variance += abstand * abstand;
    }


    return variance / size;
}


double StandardDeviation(int array[], int size)
{
    if(size <= 0)
    {
        return 0.0;
    }


    return sqrt(Variance(array, size));
}


void Normalize(int input[], double output[], int size)
{
    if(size <= 0)
    {
        return;
    }


    int min = input[0];
    int max = input[0];


    for(int i = 1; i < size; i++)
    {
        if(input[i] < min)
        {
            min = input[i];
        }


        if(input[i] > max)
        {
            max = input[i];
        }
    }


    // Schutz vor Division durch 0

    if(max == min)
    {
        for(int i = 0; i < size; i++)
        {
            output[i] = 0.0;
        }

        return;
    }



    for(int i = 0; i < size; i++)
    {
        output[i] = (double)(input[i] - min) / (max - min);
    }
}


int Clamp(int value, int min, int max)
{
    if(value < min)
    {
        return min;
    }


    if(value > max)
    {
        return max;
    }


    return value;
}


double CoefficientOfVariation(int array[], int size)
{
    if(size <= 0)
    {
        return 0.0;
    }


    double mean = Mean(array, size);


    if(mean == 0)
    {
        return 0.0;
    }


    return StandardDeviation(array, size) / mean;
}


double Percentile(int array[], int size, double percentile)
{
    if(size <= 0)
    {
        return 0.0;
    }


    if(percentile < 0 || percentile > 1)
    {
        return 0.0;
    }


    // Array muss sortiert sein

    int index = (int)((size - 1) * percentile);


    return array[index];
}


void Histogram(int array[], int size, int histogram[], int bins)
{
    if(size <= 0 || bins <= 0)
    {
        return;
    }


    for(int i = 0; i < bins; i++)
    {
        histogram[i] = 0;
    }


    for(int i = 0; i < size; i++)
    {
        int value = array[i];


        if(value >= 0 && value < bins)
        {
            histogram[value]++;
        }
    }
}


void MovingAverage(int input[], double output[], int size, int window)
{
    if(window <= 0 || window > size)
    {
        return;
    }


    for(int i = 0; i <= size - window; i++)
    {
        double sum = 0.0;


        for(int j = 0; j < window; j++)
        {
            sum += input[i + j];
        }


        output[i] = sum / window;
    }
}
