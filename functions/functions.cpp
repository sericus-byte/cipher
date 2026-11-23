#include <ctime>
#include <cstdlib>
#include <random>
#include <cmath>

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




