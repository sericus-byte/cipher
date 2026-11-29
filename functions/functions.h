#pragma once

#include <string>
using namespace std;

int randomNum(int suggestedLength);
int gridDimensions(string difficulty);
void hideCells(int array[], int SIZE);
int sumCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int mulitplyCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int divisionCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int isAPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int isGPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int isHPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);