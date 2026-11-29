#include <ctime>
#include <cstdlib>
#include <random>
#include <string>
#include <cmath>
using namespace std;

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
    for (int i = 0; i < SIZE; i++)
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
    for (int i = 0; i < SIZE; i++)
    {
        if (Boxes[i] && !Hidden[i])
        multiplied += BoxesValues[i];
    }


    return multiplied;
}

int divisionCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{

    // this divides the value of two boxes which are needed to be divide.
    int answer = 0;
    bool first = true;   // true until we find the first selected box

    for (int i = 0; i < SIZE; i++)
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
