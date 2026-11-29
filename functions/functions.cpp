#include <ctime>
#include <cstdlib>
#include <random>
#include <string>
#include <cmath>
using namespace std;

// My game will only deal with integers so that it's easier for players to play, therefore, only integer logic is used.

int randomNum(int Length)
{

    //First part basically seeds ONCE, otherwise if two calls are made within a second, it'll give same no.

    static bool seeded = false;
    if (!seeded) {
        srandom(time(0));
        seeded = true;
    }

    int number = 0;

    // The loop runs until the amount of times Length given and generates a n digit random number.

    while(Length--)
    {
        number = (number * 10 + random() % 10);
    }

    return number;
}

int gridDimensions(string difficulty)
{
    // Since Grid is a square, therefore, we just need to return a single value.
    if (difficulty == "simple")
    return 3;
    else if (difficulty == "moderate")
    return 5;
    else if (difficulty == "hardcore")
    return 7;
    else
    return 8;
}

void removeDuplicatesArray(int array[], int SIZE)
{
    for (int i = 0; i < SIZE; i++)
    {
        for (int j = 0; j < SIZE; j++)
        {
            if (array[i] == array[j] && array[i] != -1 && i != j)
            {
                array[i] = -1;
            }
        }
    }
}

void hideCells(int array[], int SIZE)
{

    // this function takes the size, squares it to get the total number of cells, initilizes the array to zero, (array being passed is same length as number of cells in grid.)
    // then it randomly adds 1 at the place to be hidden, uses do while so that if already hidden it again chooses another one.
    int total = SIZE * SIZE;
    int maxHiddenCells = floor(pow(SIZE, 2) / 2);

    // set everything to 0 first
    for (int i = 0; i < total; i++)
        array[i] = 0;

    // place 1s at random, unique positions, not 100% random, but enough for this game.
    while (maxHiddenCells--)
    {
        int pos;
        do {
            pos = rand() % total;
        } while (array[pos] == 1);   // pick again if already hidden


        array[pos] = 1;
    }
}

int sumCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{

    // okay so what this function does is that it sums the boxes required, all the boxes which are required to be sum will have 1 in boxes array and their values stored in boxesvalue.
    int sum = 0;
    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (Boxes[i] && !Hidden[i])
        sum += BoxesValues[i];
    }


    return sum;
}

int mulitplyCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{

    // okay so what this function does is that it multiplies the boxes required, all the boxes which are required to be multipled will have 1 in boxes array and their values stored in boxesvalue.
    int multiplied = 1;
    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (Boxes[i] && !Hidden[i])
        multiplied += BoxesValues[i];
    }


    return multiplied;
}

int divisionCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{

    // this divides the value of two boxes which are needed to be divide, doesn't do more than 2, to make game simplier and easy to play, otherwise, the answer could be in points which might be highy inconvenient.
    int answer = 0;
    bool first = true;   // true until we find the first selected box

    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (Boxes[i] && !Hidden[i])
        {
            if (first)
            {
                answer = BoxesValues[i];   // first selected box is the dividend
                first = false;
            }
            else
            {
                if (BoxesValues[i] == 0)
                    return -67;              // returns error code -67 if the divisor is zero.
                answer = answer / BoxesValues[i];
            }
        }
    }

    return answer;
}

int isAPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{
    // is AP
    int commonDifference = 0, value1, value2;;
    bool first = true;
    bool second = true;
    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (first && Boxes[i] && !Hidden[i])
        {
            value1 = BoxesValues[i];
            first = false;
        }
        else if (second && Boxes[i] && !Hidden[i])
        {
            value2 = BoxesValues[i];
            commonDifference = (value2 - value1);
            second = false;
        }
        else if(Boxes[i] && !Hidden[i])
        {
            if (value2 + commonDifference == BoxesValues[i])
            {
                value2 = BoxesValues[i];
            }
            else
            {
                return 0; // Not an AP
            }
        }


    }

    return 1;
}

int isGPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{
    // is GP
    int commonRatio = 0, value1, value2;;
    bool first = true;
    bool second = true;
    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (first && Boxes[i] && !Hidden[i])
        {
            value1 = BoxesValues[i];
            if (!value1)
                return 0;
            first = false;
        }
        else if (second && Boxes[i] && !Hidden[i])
        {
            value2 = BoxesValues[i];
           if (!value2 || value2 % value1 != 0)
                return 0;                 // zero or non-integer ratio
            commonRatio = (value2 / value1);
            second = false;
        }
        else if(Boxes[i] && !Hidden[i])
        {
            if (value2 * commonRatio == BoxesValues[i])
            {
                value2 = BoxesValues[i];
            }
            else
            {
                return 0; // Not an GP
            }
        }


    }

    return 1;
}

int isHPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{
    // is HP
    int value1 = 0, value2 = 0;
    bool first = true;
    bool second = true;
    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (first && Boxes[i] && !Hidden[i])
        {
            value1 = BoxesValues[i];
            if (!value1)
                return 0;
            first = false;
        }
        else if (second && Boxes[i] && !Hidden[i])
        {
            value2 = BoxesValues[i];
            if (!value2)
                return 0;
            second = false;
        }
        else if(Boxes[i] && !Hidden[i])
        {
            int value3 = BoxesValues[i];
            if (!value3)
                return 0;

            // 1/value1, 1/value2, 1/value3 must be an AP
            if (2 * value1 * value3 == value2 * (value1 + value3))
            {
                value1 = value2;
                value2 = value3;
            }
            else
            {
                return 0; // Not an HP
            }
        }
    }

    return 1;
}