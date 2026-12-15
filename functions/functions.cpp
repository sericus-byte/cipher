#include <ctime>
#include <cstdlib>
#include <random>
#include <string>
#include <cmath>
#include <raylib.h>
#include "functions.h"
using namespace std;

extern Color stoneOuterColor;
extern Color rectanglesColor;
extern Color hoverColor;
extern Color borderColor;
extern Color textColor;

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
            pos = random() % total;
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
        multiplied *= BoxesValues[i];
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

int congruenceModulo(int Boxes[], int BoxesValues[], int Hidden[], int SIZE, int mod)
{
    int firstValue = 0;
    bool first = true;

    if (mod <= 0)
        return 0;

    for (int i = 0; i < SIZE * SIZE; i++)
    {
        if (Boxes[i] && !Hidden[i])
        {
            if (first)
            {
                firstValue = BoxesValues[i] % mod;
                first = false;
            }
            else if (BoxesValues[i] % mod != firstValue)
            {
                return 0;
            }
        }
    }

    return !first;
}

int modOfNegativeNumbers(int number, int modulo)
{
    return ((number % modulo) + modulo)% modulo;
}



int subtractionCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE)
{
    // first selected box is the one we subtract from, every other selected box gets subtracted as well.
    // the game only ever selects two boxes for this, to keep the maths friendly.
    int answer = 0;
    bool first = true;

    for (int i = 0; i < SIZE*SIZE; i++)
    {
        if (Boxes[i] && !Hidden[i])
        {
            if (first)
            {
                answer = BoxesValues[i];
                first = false;
            }
            else
            {
                answer -= BoxesValues[i];
            }
        }
    }

    return answer;
}



static Color withAlpha(Color c, unsigned char a)
{
    c.a = a;
    return c;
}

// random number from 0 to count-1
static int pickIndex(int count)
{
    return randomNum(3) % count;
}

// random number from 1 to maxValue
static int randomValue(int maxValue)
{
    return randomNum(3) % maxValue + 1;
}

static int gcdInt(int a, int b)
{
    while (b)
    {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static int lcmInt(int a, int b)
{
    return a / gcdInt(a, b) * b;
}

// index (in the size x size grid) of the position-th box of a row or a column.
// clueIndex 0 to n-1 is a row, size to 2*size-1 is a column.
static int lineCell(int size, int clueIndex, int pos)
{
    if (clueIndex < size)
        return clueIndex * size + pos;
    return pos * size + (clueIndex - size);
}

// asks gp, hp, ap functions whether a sequence really is one
static bool validProgression(int type, const int seq[], int length)
{
    int values[MAX_CELLS] = {0};
    int mask[MAX_CELLS] = {0};
    int none[MAX_CELLS] = {0};

    for (int i = 0; i < length; i++)
    {
        values[i] = seq[i];
        mask[i] = 1;
    }

    if (type == COND_AP)
        return isAPCondition(mask, values, none, MAX_GRID) == 1;
    if (type == COND_GP)
        return isGPCondition(mask, values, none, MAX_GRID) == 1;
    if (type == COND_HP)
        return isHPCondition(mask, values, none, MAX_GRID) == 1;
    return 0;
}

// Collects every whole-number progression of the given type and length.
// If pinPos >= 0 the progression must have pinVal at that position (used so a row can cross a column that is already fixed).
static int collectProgressions(int type, int length, int pinPos, int pinVal, int out[][MAX_GRID], int maxOut)
{
    int count = 0;
    int seq[MAX_GRID];
    bool pinned = (pinPos >= 0);
    int limit = 999;

    auto consider = [&]()
    {
        if (count >= maxOut)
            return;
        for (int i = 0; i < length; i++)
            if (seq[i] < 1 || seq[i] > limit)
                return;
        if (pinned && seq[pinPos] != pinVal)
            return;
        if (!validProgression(type, seq, length))
            return;
        for (int i = 0; i < length; i++)
            out[count][i] = seq[i];
        count++;
    };

    if (type == COND_AP)
    {
        // a, a+d, a+2d ... (d may be negative so the sequence can also go down)
        limit = pinned ? 500 : 40;
        for (int d = -4; d <= 4; d++)
        {
            if (d == 0)
                continue;
            for (int a = 1; a <= limit; a++)
            {
                for (int i = 0; i < length; i++)
                    seq[i] = a + i * d;
                consider();
            }
        }
    }
    else if (type == COND_GP)
    {
        // a, a*q, a*q^2 ... with a whole-number ratio, because the game only deals with integers
        limit = pinned ? 500 : 500;
        for (int q = 2; q <= 3; q++)
        {
            for (int a = 1; a <= (pinned ? 999 : 6); a++)
            {
                int v = a;
                for (int i = 0; i < length; i++)
                {
                    seq[i] = v;
                    v *= q;
                }
                consider();
            }
        }
    }
    else if (type == COND_HP)
    {
        // reciprocals of an AP: if t is an AP, then M/t (M = lcm of the terms) is a whole-number HP
        limit = pinned ? 500 : 420;
        for (int d = -3; d <= 3; d++)
        {
            if (d == 0)
                continue;
            for (int a = 1; a <= 14; a++)
            {
                int terms[MAX_GRID];
                bool ok = true;
                int m = 1;
                for (int i = 0; i < length; i++)
                {
                    terms[i] = a + i * d;
                    if (terms[i] < 1 || terms[i] > 14)
                        ok = false;
                }
                if (!ok)
                    continue;
                for (int i = 0; i < length; i++)
                    m = lcmInt(m, terms[i]);
                for (int i = 0; i < length; i++)
                    seq[i] = m / terms[i];
                consider();
            }
        }
    }

    return count;
}

// writes a sequence into a row / column of the solution and marks the whole line as the condition
static void applyProgression(Level &level, int clueIndex, int type, const int seq[])
{
    int size = level.size;
    LineClue &clue = level.clues[clueIndex];

    clue.type = type;
    clue.target = 0;

    for (int i = 0; i < size; i++)
    {
        int cell = lineCell(size, clueIndex, i);
        level.solution[cell] = seq[i];
        clue.mask[cell] = 1;
    }
}

// Intermediate: one column and a couple of rows become AP / GP / HP lines.
// The column is made first, then every progression row is fitted through the box where it crosses that column.
static void placeProgressions(Level &level)
{
    static int candidates[1200][MAX_GRID];
    int size = level.size;
    int types[3] = {COND_AP, COND_GP, COND_HP};

    int progressionColumn = pickIndex(size);
    int clueOfColumn = size + progressionColumn;
    bool columnPlaced = false;

    int offset = pickIndex(3);
    for (int t = 0; t < 3 && !columnPlaced; t++)
    {
        int type = types[(offset + t) % 3];
        int count = collectProgressions(type, size, -1, 0, candidates, 1200);
        if (count > 0)
        {
            applyProgression(level, clueOfColumn, type, candidates[pickIndex(count)]);
            columnPlaced = true;
        }
    }

    int rowsWanted = size / 2; // 2 rows on the 5x5 grid
    int rowsPlaced = 0;

    for (int attempt = 0; attempt < 60 && rowsPlaced < rowsWanted; attempt++)
    {
        int row = pickIndex(size);
        if (level.clues[row].type != COND_NONE)
            continue;

        int pinPos = columnPlaced ? progressionColumn : -1;
        int pinVal = columnPlaced ? level.solution[row * size + progressionColumn] : 0;

        int start = pickIndex(3);
        for (int t = 0; t < 3; t++)
        {
            int type = types[(start + t) % 3];
            int count = collectProgressions(type, size, pinPos, pinVal, candidates, 1200);
            if (count > 0)
            {
                applyProgression(level, row, type, candidates[pickIndex(count)]);
                rowsPlaced++;
                break;
            }
        }
    }
}

// Gives a row / column one of: sum, multiplication, division, subtraction.
// Only conditions that really work for the numbers in that line are allowed (exact division, no negative answers, small products).
static void chooseArithmeticClue(Level &level, int clueIndex)
{
    int size = level.size;
    int v[MAX_GRID];
    for (int i = 0; i < size; i++)
        v[i] = level.solution[lineCell(size, clueIndex, i)];

    // slot 0 = sum, 1 = multiply, 2 = division, 3 = subtraction
    int segStart[4][2 * MAX_GRID];
    int segLen[4][2 * MAX_GRID];
    int segCount[4] = {0, 0, 0, 0};

    // sum always uses the whole line
    segStart[0][0] = 0;
    segLen[0][0] = size;
    segCount[0] = 1;

    for (int start = 0; start < size; start++)
    {
        // multiplication of 2 or 3 neighbouring boxes (kept small so it stays friendly)
        for (int len = 2; len <= 3 && start + len <= size; len++)
        {
            int product = 1;
            for (int k = 0; k < len; k++)
                product *= v[start + k];
            if (product <= 400)
            {
                segStart[1][segCount[1]] = start;
                segLen[1][segCount[1]] = len;
                segCount[1]++;
            }
        }

        if (start + 2 <= size)
        {
            int a = v[start];
            int b = v[start + 1];

            // division: exact, and the answer is at least 2
            if (b != 0 && a % b == 0 && a / b >= 2)
            {
                segStart[2][segCount[2]] = start;
                segLen[2][segCount[2]] = 2;
                segCount[2]++;
            }

            // subtraction: first minus second, never negative or zero
            if (a > b)
            {
                segStart[3][segCount[3]] = start;
                segLen[3][segCount[3]] = 2;
                segCount[3]++;
            }
        }
    }

    // pick one of the possible kinds first (so sum doesn't drown out the others), then a place for it
    int usable[4];
    int usableCount = 0;
    for (int s = 0; s < 4; s++)
        if (segCount[s] > 0)
            usable[usableCount++] = s;

    int slot = usable[pickIndex(usableCount)];
    int seg = pickIndex(segCount[slot]);

    LineClue &clue = level.clues[clueIndex];
    for (int k = 0; k < segLen[slot][seg]; k++)
        clue.mask[lineCell(size, clueIndex, segStart[slot][seg] + k)] = 1;

    // the target comes straight from the condition functions, run on the full solution
    if (slot == 0)
    {
        clue.type = COND_SUM;
        clue.target = sumCondition(clue.mask, level.solution, level.noHidden, size);
    }
    else if (slot == 1)
    {
        clue.type = COND_MULTIPLY;
        clue.target = mulitplyCondition(clue.mask, level.solution, level.noHidden, size);
    }
    else if (slot == 2)
    {
        clue.type = COND_DIVISION;
        clue.target = divisionCondition(clue.mask, level.solution, level.noHidden, size);
    }
    else
    {
        clue.type = COND_SUBTRACTION;
        clue.target = subtractionCondition(clue.mask, level.solution, level.noHidden, size);
    }
}

void generateLevel(Level &level, string difficulty)
{
    int size = gridDimensions(difficulty);
    if (size > MAX_GRID)
        size = MAX_GRID;

    bool intermediate = (difficulty != "simple");
    int maxValue = intermediate ? 12 : 9;

    for (int attempt = 0; attempt < 100; attempt++)
    {
        level = Level{};
        level.size = size;
        level.selected = -1;
        level.hintsLeft = 3;

        // 1) random numbers for the whole grid
        for (int i = 0; i < size * size; i++)
        {
            level.solution[i] = randomValue(maxValue);
            level.entered[i] = -1;
        }

        // 2) Intermediate: some lines become AP / GP / HP lines (they rewrite those lines of the grid)
        if (intermediate)
            placeProgressions(level);

        // 3) everything else gets sum / multiplication / division / subtraction
        for (int c = 0; c < 2 * size; c++)
            if (level.clues[c].type == COND_NONE)
                chooseArithmeticClue(level, c);

        // 4) choose which boxes the player has to fill
        hideCells(level.hidden, size);

        // a hidden box that no condition touches could be anything, so just show it
        int hiddenCount = 0;
        for (int i = 0; i < size * size; i++)
        {
            bool covered = false;
            for (int c = 0; c < 2 * size; c++)
                if (level.clues[c].mask[i])
                    covered = true;

            if (level.hidden[i] && !covered)
                level.hidden[i] = 0;

            if (level.hidden[i])
                hiddenCount++;
        }

        if (hiddenCount >= 2)
            break;
    }

    for (int i = 0; i < size * size; i++)
    {
        if (level.hidden[i])
        {
            level.selected = i;
            break;
        }
    }

    level.solved = levelComplete(level);
}


//checking answers

bool lineSatisfied(const Level &level, int clueIndex)
{
    int size = level.size;
    const LineClue &clue = level.clues[clueIndex];

    // The functions take non-const arrays, so work on copies
    int mask[MAX_CELLS];
    int values[MAX_CELLS];
    int none[MAX_CELLS];

    for (int i = 0; i < MAX_CELLS; i++)
    {
        mask[i] = clue.mask[i];
        none[i] = 0;
        values[i] = (level.hidden[i]) ? level.entered[i] : level.solution[i];

        // a box in this condition that is still empty means the line can't be satisfied yet
        if (mask[i] && level.hidden[i] && level.entered[i] < 0)
            return false;
    }

    switch (clue.type)
    {
    case COND_SUM:
        return sumCondition(mask, values, none, size) == clue.target;

    case COND_MULTIPLY:
        return mulitplyCondition(mask, values, none, size) == clue.target;

    case COND_DIVISION:
    {
        // must divide exactly, no sneaky rounding
        int taken = 0, first = 0, second = 0;
        for (int i = 0; i < size * size; i++)
        {
            if (mask[i])
            {
                if (taken == 0) first = values[i];
                else second = values[i];
                taken++;
            }
        }
        if (second == 0 || first % second != 0)
            return false;
        return divisionCondition(mask, values, none, size) == clue.target;
    }

    case COND_SUBTRACTION:
        return subtractionCondition(mask, values, none, size) == clue.target;

    case COND_AP:
        return isAPCondition(mask, values, none, size) == 1;

    case COND_GP:
        return isGPCondition(mask, values, none, size) == 1;

    case COND_HP:
        return isHPCondition(mask, values, none, size) == 1;
    }

    return false;
}

bool levelComplete(const Level &level)
{
    for (int c = 0; c < 2 * level.size; c++)
        if (!lineSatisfied(level, c))
            return false;
    return true;
}


//player input

void enterDigit(Level &level, int digit)
{
    int s = level.selected;
    if (level.solved || s < 0 || !level.hidden[s])
        return;

    int current = level.entered[s];
    int next = (current < 0) ? digit : current * 10 + digit;

    if (next > 999)
        return;

    level.entered[s] = next;
    level.solved = levelComplete(level);
    if (level.solved)
        level.selected = -1;
}

void eraseDigit(Level &level)
{
    int s = level.selected;
    if (level.solved || s < 0 || !level.hidden[s])
        return;

    int current = level.entered[s];
    if (current < 0)
        return;

    level.entered[s] = (current < 10) ? -1 : current / 10;
}

// moves the selection in a direction, skipping boxes that are already shown
void moveSelection(Level &level, int rowStep, int colStep)
{
    int size = level.size;
    if (level.solved || level.selected < 0)
        return;

    int row = level.selected / size + rowStep;
    int col = level.selected % size + colStep;

    while (row >= 0 && row < size && col >= 0 && col < size)
    {
        if (level.hidden[row * size + col])
        {
            level.selected = row * size + col;
            return;
        }
        row += rowStep;
        col += colStep;
    }
}

bool useHint(Level &level)
{
    if (level.solved || level.hintsLeft <= 0)
        return false;

    int size = level.size;
    int target = level.selected;

    // reveal the selected box, or a random hidden one if nothing is selected
    if (target < 0 || !level.hidden[target])
    {
        int options[MAX_CELLS];
        int count = 0;
        for (int i = 0; i < size * size; i++)
            if (level.hidden[i])
                options[count++] = i;

        if (count == 0)
            return false;
        target = options[pickIndex(count)];
    }

    level.hidden[target] = 0;
    level.hinted[target] = 1;
    level.entered[target] = -1;
    level.hintsLeft--;

    if (level.selected == target)
    {
        level.selected = -1;
        for (int i = 0; i < size * size; i++)
        {
            if (level.hidden[i])
            {
                level.selected = i;
                break;
            }
        }
    }

    level.solved = levelComplete(level);
    if (level.solved)
        level.selected = -1;

    return true;
}

string clueDescription(const Level &level, int clueIndex)
{
    const LineClue &clue = level.clues[clueIndex];
    string order = (clueIndex < level.size) ? "left to right" : "top to bottom";

    switch (clue.type)
    {
    case COND_SUM:
        return "highlighted boxes add up to " + to_string(clue.target);
    case COND_MULTIPLY:
        return "highlighted boxes multiply to " + to_string(clue.target);
    case COND_DIVISION:
        return "first / second highlighted box = " + to_string(clue.target) + " (" + order + ")";
    case COND_SUBTRACTION:
        return "first - second highlighted box = " + to_string(clue.target) + " (" + order + ")";
    case COND_AP:
        return "boxes form an AP: same difference each step";
    case COND_GP:
        return "boxes form a GP: times the same whole number each step";
    case COND_HP:
        return "boxes form an HP: their reciprocals form an AP";
    }

    return "";
}


//colors

const Color kNavy = {30, 41, 59, 255};
const Color kMuted = {100, 116, 139, 255};
const Color kCardEdge = {203, 213, 225, 255};
const Color kDeepBlue = {37, 99, 235, 255};
const Color kAmber = {251, 191, 36, 255};
const Color kGreen = {34, 197, 94, 255};
const Color kDeepGreen = {22, 163, 74, 255};
const Color kRowAccent = {139, 92, 246, 255};  // violet, used for the selected row
const Color kColAccent = {249, 115, 22, 255};  // orange, used for the selected column

struct GridLayout
{
    float cell, gap, startX, startY, gridW;
    float badgeGap, badgeW, badgeH, colBadgeH;
};

GridLayout computeLayout(int size)
{
    GridLayout g;

    g.gap = (size <= 3) ? 14.0f : (size <= 5 ? 10.0f : 8.0f);

    float avail = 396.0f; // square space the grid may use
    g.cell = (avail - (size - 1) * g.gap) / size;
    if (g.cell > 104.0f)
        g.cell = 104.0f;

    g.gridW = size * g.cell + (size - 1) * g.gap;

    g.badgeGap = 34.0f;                         // room for the board card, then a little air
    g.badgeW = 104.0f;                          // clue badges at the end of each row
    g.badgeH = (g.cell < 54.0f) ? g.cell : 54.0f;
    g.colBadgeH = 46.0f;                        // clue badges under each column

    float totalW = g.gridW + g.badgeGap + g.badgeW;
    float totalH = g.gridW + g.badgeGap + g.colBadgeH;

    g.startX = (800.0f - totalW) / 2.0f;
    g.startY = 104.0f + (480.0f - totalH) / 2.0f;

    return g;
}

Rectangle cellRect(const GridLayout &g, int row, int col)
{
    return {g.startX + col * (g.cell + g.gap), g.startY + row * (g.cell + g.gap), g.cell, g.cell};
}

Rectangle clueRect(const GridLayout &g, int size, int clueIndex)
{
    if (clueIndex < size)
    {
        float y = g.startY + clueIndex * (g.cell + g.gap) + (g.cell - g.badgeH) / 2.0f;
        return {g.startX + g.gridW + g.badgeGap, y, g.badgeW, g.badgeH};
    }

    int col = clueIndex - size;
    return {g.startX + col * (g.cell + g.gap), g.startY + g.gridW + g.badgeGap, g.cell, g.colBadgeH};
}

// layered translucent rounded rectangles give a soft drop shadow
void drawSoftShadow(Rectangle r, float roundness, int layers)
{
    for (int i = layers; i >= 1; i--)
    {
        Rectangle s = {r.x - i, r.y - i + 3.0f, r.width + 2.0f * i, r.height + 2.0f * i};
        DrawRectangleRounded(s, roundness, 10, withAlpha({25, 45, 100, 255}, 11));
    }
}

void drawFittedText(const char *text, Rectangle box, int fontSize, Color color)
{
    while (fontSize > 8 && MeasureText(text, fontSize) > (int)box.width - 8)
        fontSize--;

    int w = MeasureText(text, fontSize);
    DrawText(text, (int)(box.x + (box.width - w) / 2.0f), (int)(box.y + (box.height - fontSize) / 2.0f), fontSize, color);
}

void drawCell(Rectangle r, int value, bool isHidden, bool selected, bool hinted, bool solved)
{
    const float round = 0.18f;

    drawSoftShadow(r, round, 4);

    if (!isHidden)
    {
        // boxes that are already known: clean white "card"
        DrawRectangleRounded(r, round, 10, withAlpha(WHITE, 250));
        DrawRectangleRoundedLinesEx(r, round, 10, 1.5f, hinted ? kAmber : kCardEdge);

        string text = to_string(value);
        drawFittedText(text.c_str(), r, (int)(r.height * 0.44f), kNavy);
    }
    else
    {
        // boxes the player fills: glossy blue (turns green once the puzzle is solved)
        Color base = solved ? kGreen : hoverColor;
        Color rim = solved ? kDeepGreen : kDeepBlue;

        DrawRectangleRounded(r, round, 10, base);
        DrawRectangleRounded({r.x + 3, r.y + 3, r.width - 6, r.height * 0.46f}, 0.5f, 10, withAlpha(WHITE, 55));
        DrawRectangleRoundedLinesEx(r, round, 10, 2.0f, rim);

        int fontSize = (int)(r.height * 0.44f);

        if (value < 0)
        {
            drawFittedText("?", r, fontSize, withAlpha(WHITE, 170));
        }
        else
        {
            string text = to_string(value);
            while (fontSize > 8 && MeasureText(text.c_str(), fontSize) > (int)r.width - 12)
                fontSize--;

            int w = MeasureText(text.c_str(), fontSize);
            int tx = (int)(r.x + (r.width - w) / 2.0f);
            int ty = (int)(r.y + (r.height - fontSize) / 2.0f);
            DrawText(text.c_str(), tx, ty, fontSize, WHITE);

            // blinking caret so the player sees where they are typing
            if (selected && fmod(GetTime(), 1.0) < 0.5)
                DrawRectangle(tx + w + 3, ty, 2, fontSize, WHITE);
        }
    }

    if (selected)
    {
        DrawRectangleRoundedLinesEx({r.x - 4, r.y - 4, r.width + 8, r.height + 8}, round, 10, 3.0f, kAmber);
        DrawRectangleRoundedLinesEx({r.x - 7, r.y - 7, r.width + 14, r.height + 14}, round, 10, 2.0f, withAlpha(kAmber, 80));
    }
}

void clueTexts(const LineClue &clue, const char *&top, string &big)
{
    switch (clue.type)
    {
    case COND_SUM:
        top = "SUM";
        big = to_string(clue.target);
        break;
    case COND_MULTIPLY:
        top = "MULTIPLY";
        big = to_string(clue.target);
        break;
    case COND_DIVISION:
        top = "DIVIDE";
        big = to_string(clue.target);
        break;
    case COND_SUBTRACTION:
        top = "SUBTRACT";
        big = to_string(clue.target);
        break;
    case COND_AP:
        top = "PATTERN";
        big = "AP";
        break;
    case COND_GP:
        top = "PATTERN";
        big = "GP";
        break;
    case COND_HP:
        top = "PATTERN";
        big = "HP";
        break;
    default:
        top = "";
        big = "";
    }
}

void drawBadge(Rectangle r, const LineClue &clue, bool satisfied, bool highlighted, Color accent)
{
    const float round = 0.3f;

    drawSoftShadow(r, round, 3);

    DrawRectangleRounded(r, round, 10, satisfied ? kGreen : withAlpha(WHITE, 240));

    Color edge = satisfied ? kDeepGreen : (highlighted ? accent : kCardEdge);
    DrawRectangleRoundedLinesEx(r, round, 10, highlighted ? 2.5f : 1.5f, edge);

    const char *top;
    string big;
    clueTexts(clue, top, big);

    Rectangle topBox = {r.x, r.y + 5, r.width, 14};
    Rectangle bigBox = {r.x, r.y + 18, r.width, r.height - 22};

    drawFittedText(top, topBox, 12, satisfied ? withAlpha(WHITE, 230) : kMuted);
    drawFittedText(big.c_str(), bigBox, 22, satisfied ? WHITE : kNavy);
}

void drawLevel(const Level &level, Vector2 mousePos)
{
    int n = level.size;
    GridLayout g = computeLayout(n);

    // which row / column to emphasise: the selected box's, or whichever badge the mouse is on
    int rowHi = -1, colHi = -1;
    if (level.selected >= 0)
    {
        rowHi = level.selected / n;
        colHi = n + level.selected % n;
    }
    for (int c = 0; c < 2 * n; c++)
    {
        if (CheckCollisionPointRec(mousePos, clueRect(g, n, c)))
        {
            if (c < n) rowHi = c;
            else colHi = c;
        }
    }

    // board card behind the grid
    Rectangle card = {g.startX - 20, g.startY - 20, g.gridW + 40, g.gridW + 40};
    drawSoftShadow(card, 0.06f, 6);
    DrawRectangleRounded(card, 0.06f, 12, withAlpha(WHITE, 150));
    DrawRectangleRoundedLinesEx(card, 0.06f, 12, 2.0f, withAlpha(WHITE, 230));

    // boxes
    for (int r = 0; r < n; r++)
    {
        for (int c = 0; c < n; c++)
        {
            int i = r * n + c;
            if (i == level.selected)
                continue; // drawn last, on top of the rings

            int value = level.hidden[i] ? level.entered[i] : level.solution[i];
            drawCell(cellRect(g, r, c), value, level.hidden[i], false, level.hinted[i], level.solved);
        }
    }

    // rings around the boxes that belong to the highlighted row / column condition
    for (int i = 0; i < n * n; i++)
    {
        Rectangle rc = cellRect(g, i / n, i % n);
        if (rowHi >= 0 && level.clues[rowHi].mask[i])
            DrawRectangleRoundedLinesEx({rc.x - 2, rc.y - 2, rc.width + 4, rc.height + 4}, 0.18f, 10, 2.5f, kRowAccent);
        if (colHi >= 0 && level.clues[colHi].mask[i])
            DrawRectangleRoundedLinesEx({rc.x - 5, rc.y - 5, rc.width + 10, rc.height + 10}, 0.18f, 10, 2.5f, kColAccent);
    }

    // selected box drawn last so its glow sits on top (and the caret blinks on it)
    if (level.selected >= 0)
    {
        int i = level.selected;
        drawCell(cellRect(g, i / n, i % n), level.entered[i], true, true, false, level.solved);
    }

    // clue badges at the end of each row and under each column
    for (int c = 0; c < 2 * n; c++)
    {
        Color accent = (c < n) ? kRowAccent : kColAccent;
        drawBadge(clueRect(g, n, c), level.clues[c], lineSatisfied(level, c), (c == rowHi || c == colHi), accent);
    }

    // hint panel
    Rectangle panel = {100, 598, 600, 108};
    drawSoftShadow(panel, 0.12f, 4);

    if (level.solved)
    {
        DrawRectangleRounded(panel, 0.12f, 10, {220, 252, 231, 245});
        DrawRectangleRoundedLinesEx(panel, 0.12f, 10, 2.0f, kGreen);

        drawFittedText("Puzzle solved!", {panel.x, panel.y + 14, panel.width, 34}, 30, kDeepGreen);
        drawFittedText("Every row and column condition holds. Press New Puzzle for another one.",
                       {panel.x, panel.y + 58, panel.width, 24}, 17, kNavy);
        return;
    }

    DrawRectangleRounded(panel, 0.12f, 10, withAlpha(WHITE, 235));
    DrawRectangleRoundedLinesEx(panel, 0.12f, 10, 1.5f, kCardEdge);

    DrawText("HINTS", (int)panel.x + 20, (int)panel.y + 10, 12, kMuted);

    if (rowHi < 0)
    {
        DrawText("Click a blue box and type a number to fill it in.", (int)panel.x + 20, (int)panel.y + 38, 17, kNavy);
    }
    else
    {
        string rowText = "Row " + to_string(rowHi + 1) + ": " + clueDescription(level, rowHi);
        string colText = "Column " + to_string(colHi - n + 1) + ": " + clueDescription(level, colHi);

        int fontSize = 17;
        while (fontSize > 10 && (MeasureText(rowText.c_str(), fontSize) > 548 || MeasureText(colText.c_str(), fontSize) > 548))
            fontSize--;

        DrawCircle((int)panel.x + 26, (int)panel.y + 46, 6, kRowAccent);
        DrawText(rowText.c_str(), (int)panel.x + 42, (int)panel.y + 38, fontSize, kNavy);

        DrawCircle((int)panel.x + 26, (int)panel.y + 70, 6, kColAccent);
        DrawText(colText.c_str(), (int)panel.x + 42, (int)panel.y + 62, fontSize, kNavy);
    }

    DrawText("Type digits, Backspace erases, arrow keys move, H = hint, N = new puzzle",
             (int)panel.x + 20, (int)panel.y + 88, 12, kMuted);
}


// mouse & keyboard inputs

void updateLevelInput(Level &level, Vector2 mousePos)
{
    int n = level.size;
    GridLayout g = computeLayout(n);

    // keep the character queue empty even when the puzzle is solved
    int ch;
    while ((ch = GetCharPressed()) > 0)
    {
        if (ch >= '0' && ch <= '9')
            enterDigit(level, ch - '0');
    }

    if (level.solved)
        return;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        for (int i = 0; i < n * n; i++)
        {
            if (level.hidden[i] && CheckCollisionPointRec(mousePos, cellRect(g, i / n, i % n)))
                level.selected = i;
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
        eraseDigit(level);

    if (IsKeyPressed(KEY_LEFT))  moveSelection(level, 0, -1);
    if (IsKeyPressed(KEY_RIGHT)) moveSelection(level, 0, 1);
    if (IsKeyPressed(KEY_UP))    moveSelection(level, -1, 0);
    if (IsKeyPressed(KEY_DOWN))  moveSelection(level, 1, 0);

    // Enter / Tab jump to the next hidden box
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_TAB))
    {
        for (int step = 1; step <= n * n; step++)
        {
            int i = ((level.selected < 0 ? -1 : level.selected) + step) % (n * n);
            if (level.hidden[i])
            {
                level.selected = i;
                break;
            }
        }
    }
}


void drawPremiumButton(Rectangle rect, const char *label, int fontSize, bool hovered, bool active, bool enabled)
{
    const float round = 0.3f;

    bool pressed = enabled && hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Rectangle b = rect;
    if (pressed)
        b.y += 2; // tiny "push down" feel

    if (!pressed)
        drawSoftShadow(b, round, 4);

    Color base = !enabled ? Color{190, 200, 214, 255} : ((hovered || active) ? hoverColor : rectanglesColor);
    Color rim = !enabled ? Color{160, 174, 192, 255} : kDeepBlue;

    DrawRectangleRounded(b, round, 12, base);
    DrawRectangleRounded({b.x + 3, b.y + 3, b.width - 6, b.height * 0.46f}, 0.5f, 10, withAlpha(WHITE, enabled ? 50 : 70));
    DrawRectangleRoundedLinesEx(b, round, 12, 2.0f, rim);

    if (active)
        DrawRectangleRoundedLinesEx({b.x - 4, b.y - 4, b.width + 8, b.height + 8}, round, 12, 2.5f, kAmber);

    int w = MeasureText(label, fontSize);
    int tx = (int)(b.x + (b.width - w) / 2.0f);
    int ty = (int)(b.y + (b.height - fontSize) / 2.0f);

    DrawText(label, tx, ty + 1, fontSize, withAlpha(BLACK, 40)); // soft text shadow
    DrawText(label, tx, ty, fontSize, WHITE);
}

void drawTitleText(const char *text, int fontSize, int y)
{
    int w = MeasureText(text, fontSize);
    int x = (800 - w) / 2;

    DrawText(text, x + 2, y + 3, fontSize, withAlpha({25, 45, 100, 255}, 40));
    DrawText(text, x, y, fontSize, textColor);
}