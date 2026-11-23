#include <iostream>
#include "functions/functions.h"
#include <cmath>
using namespace std;

int main()
{
    const int SIZE = pow(gridDimensions("simple"),2);
    int array[SIZE];
    hideCells(array, gridDimensions("simple"));
    for (int i: array)
    cout << i <<  " ";
    return 0;
}