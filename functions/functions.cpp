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

int hideCells(int array[], int gridSIZE)
{
    int total = gridSIZE * gridSIZE;
    int maxHide = randomNum(3) % (total - 3);
    int parity = randomNum(1) % 2;   // 0 = even indices, 1 = odd indices
    int placed = 0;

    // starting everything at -1
    for (int i = 0; i < total; i++)
        array[i] = -1;

    // started filling chosen even/odd blocks with random values
    for (int i = parity; i < total && placed < maxHide; i += 2)
    {
        array[i] = randomNum(1);
        placed++;
    }

    removeDuplicatesArray(array, total);

    return maxHide;
}




