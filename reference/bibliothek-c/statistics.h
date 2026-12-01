#ifndef STATISTICS_H
#define STATISTICS_H

#include <stdbool.h>


int Sum(int array[], int size);

double Mean(int array[], int size);

double Median(int array[], int size);

int Min(int array[], int size);

int Max(int array[], int size);

int Range(int array[], int size);

double Variance(int array[], int size);

double StandardDeviation(int array[], int size);

void Normalize(int input[], double output[], int size);

int Clamp(int value, int min, int max);

double CoefficientOfVariation(int array[], int size);

double Percentile(int array[], int size, double percentile);

void Histogram(int array[], int size, int histogram[], int bins);

void MovingAverage(int input[], double output[], int size, int window);



#endif