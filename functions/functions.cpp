#include <random>
#include <string>
#include "functions.h"
using namespace std;

// My game will only deal with integers so that it's easier for players to play, therefore, only integer logic is used.

// One random number engine for the whole game, seeded once from the system.
mt19937 randomEngine{random_device{}()};

// random number from 0 to count-1
int randomBelow(int count)
{
    return uniform_int_distribution<int>(0, count - 1)(randomEngine);
}

int randomNum(int Length)
{
    int number = 0;

    // The loop runs until the amount of times Length given and generates a n digit random number.
    while(Length--)
    {
        number = (number * 10 + randomBelow(10));
    }

    return number;
}

int gridDimensions(const string &difficulty)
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

// generic 1D helper, unchanged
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

// Marks half of the SIZE x SIZE cells as hidden (1), everything else 0.
// Picks random unique positions, not 100% random, but enough for this game.
void hideCells(int hidden[][MAX_GRID], int SIZE)
{
    int total = SIZE * SIZE;
    int hiddenLeft = total / 2;

    for (int r = 0; r < MAX_GRID; r++)
        for (int c = 0; c < MAX_GRID; c++)
            hidden[r][c] = 0;

    while (hiddenLeft--)
    {
        int row, col;
        do {
            int pos = randomBelow(total);
            row = pos / SIZE;
            col = pos % SIZE;
        } while (hidden[row][col] == 1);   // pick again if already hidden

        hidden[row][col] = 1;
    }
}

// Condition functions.
// Boxes marks which cells count (1), BoxesValues holds the numbers, Hidden marks cells to ignore.
// Cells are always visited in row-major order, same as the old flat version.

int sumCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    int sum = 0;
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (Boxes[r][c] && !Hidden[r][c])
                sum += BoxesValues[r][c];

    return sum;
}

int mulitplyCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    int multiplied = 1;
    for (int r = 0; r < SIZE; r++)
        for (int c = 0; c < SIZE; c++)
            if (Boxes[r][c] && !Hidden[r][c])
                multiplied *= BoxesValues[r][c];

    return multiplied;
}

int divisionCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    // divides the values of the selected boxes in order, the game never uses more than 2
    // so the answer is always a whole number.
    int answer = 0;
    bool first = true;   // true until we find the first selected box

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (Boxes[r][c] && !Hidden[r][c])
            {
                if (first)
                {
                    answer = BoxesValues[r][c];   // first selected box is the dividend
                    first = false;
                }
                else
                {
                    if (BoxesValues[r][c] == 0)
                        return -67;               // error code -67 if the divisor is zero
                    answer = answer / BoxesValues[r][c];
                }
            }
        }
    }

    return answer;
}

int isAPCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    int commonDifference = 0, value1 = 0, value2 = 0;
    bool first = true;
    bool second = true;

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (!Boxes[r][c] || Hidden[r][c])
                continue;

            if (first)
            {
                value1 = BoxesValues[r][c];
                first = false;
            }
            else if (second)
            {
                value2 = BoxesValues[r][c];
                commonDifference = value2 - value1;
                second = false;
            }
            else if (value2 + commonDifference == BoxesValues[r][c])
            {
                value2 = BoxesValues[r][c];
            }
            else
            {
                return 0; // Not an AP
            }
        }
    }

    return 1;
}

int isGPCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    int commonRatio = 0, value1 = 0, value2 = 0;
    bool first = true;
    bool second = true;

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (!Boxes[r][c] || Hidden[r][c])
                continue;

            if (first)
            {
                value1 = BoxesValues[r][c];
                if (!value1)
                    return 0;
                first = false;
            }
            else if (second)
            {
                value2 = BoxesValues[r][c];
                if (!value2 || value2 % value1 != 0)
                    return 0;                 // zero or non-integer ratio
                commonRatio = value2 / value1;
                second = false;
            }
            else if (value2 * commonRatio == BoxesValues[r][c])
            {
                value2 = BoxesValues[r][c];
            }
            else
            {
                return 0; // Not a GP
            }
        }
    }

    return 1;
}

int isHPCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    int value1 = 0, value2 = 0;
    bool first = true;
    bool second = true;

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (!Boxes[r][c] || Hidden[r][c])
                continue;

            if (first)
            {
                value1 = BoxesValues[r][c];
                if (!value1)
                    return 0;
                first = false;
            }
            else if (second)
            {
                value2 = BoxesValues[r][c];
                if (!value2)
                    return 0;
                second = false;
            }
            else
            {
                int value3 = BoxesValues[r][c];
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
    }

    return 1;
}

int congruenceModulo(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE, int mod)
{
    int firstValue = 0;
    bool first = true;

    if (mod <= 0)
        return 0;

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (Boxes[r][c] && !Hidden[r][c])
            {
                if (first)
                {
                    firstValue = BoxesValues[r][c] % mod;
                    first = false;
                }
                else if (BoxesValues[r][c] % mod != firstValue)
                {
                    return 0;
                }
            }
        }
    }

    return !first;
}

int modOfNegativeNumbers(int number, int modulo)
{
    return ((number % modulo) + modulo) % modulo;
}

int subtractionCondition(int Boxes[][MAX_GRID], int BoxesValues[][MAX_GRID], int Hidden[][MAX_GRID], int SIZE)
{
    // first selected box is the one we subtract from, every other selected box gets subtracted.
    // the game only ever selects two boxes for this, to keep the maths friendly.
    int answer = 0;
    bool first = true;

    for (int r = 0; r < SIZE; r++)
    {
        for (int c = 0; c < SIZE; c++)
        {
            if (Boxes[r][c] && !Hidden[r][c])
            {
                if (first)
                {
                    answer = BoxesValues[r][c];
                    first = false;
                }
                else
                {
                    answer -= BoxesValues[r][c];
                }
            }
        }
    }

    return answer;
}


// Level generator

int pickIndex(int count)
{
    return randomBelow(count);
}

// random number from 1 to maxValue
int randomValue(int maxValue)
{
    return randomBelow(maxValue) + 1;
}

int gcdInt(int a, int b)
{
    while (b)
    {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int lcmInt(int a, int b)
{
    return a / gcdInt(a, b) * b;
}

// row / column of the pos-th box of a line.
// clueIndex 0 to size-1 is a row, size to 2*size-1 is a column.
void lineCell(int size, int clueIndex, int pos, int &row, int &col)
{
    if (clueIndex < size)
    {
        row = clueIndex;
        col = pos;
    }
    else
    {
        row = pos;
        col = clueIndex - size;
    }
}

// asks gp, hp, ap functions whether a sequence really is one.
// The sequence is placed in the first row of a scratch grid, nothing else is marked.
bool validProgression(ConditionType type, const int seq[], int length)
{
    int values[MAX_GRID][MAX_GRID] = {{0}};
    int mask[MAX_GRID][MAX_GRID] = {{0}};
    int none[MAX_GRID][MAX_GRID] = {{0}};

    for (int i = 0; i < length; i++)
    {
        values[0][i] = seq[i];
        mask[0][i] = 1;
    }

    if (type == COND_AP)
        return isAPCondition(mask, values, none, MAX_GRID) == 1;
    if (type == COND_GP)
        return isGPCondition(mask, values, none, MAX_GRID) == 1;
    if (type == COND_HP)
        return isHPCondition(mask, values, none, MAX_GRID) == 1;
    return false;
}

// room for this many candidate progressions (each one is a row of MAX_GRID numbers)
const int MAX_CANDIDATES = 1200;

// If seq is a valid progression (all numbers in 1..limit, and it has pinVal at pinPos when pinPos >= 0),
// it is copied into out[count] and the new count is returned. Otherwise count is returned unchanged.
int tryAddProgression(ConditionType type, const int seq[], int length, int limit, int pinPos, int pinVal, int out[][MAX_GRID], int count)
{
    if (count >= MAX_CANDIDATES)
        return count;
    for (int i = 0; i < length; i++)
        if (seq[i] < 1 || seq[i] > limit)
            return count;
    if (pinPos >= 0 && seq[pinPos] != pinVal)
        return count;
    if (!validProgression(type, seq, length))
        return count;

    for (int i = 0; i < length; i++)
        out[count][i] = seq[i];
    return count + 1;
}

// Fills out with every whole-number progression of the given type and length and returns how many were found.
// If pinPos >= 0 the progression must have pinVal at that position.
int collectProgressions(ConditionType type, int length, int pinPos, int pinVal, int out[][MAX_GRID])
{
    int count = 0;
    int seq[MAX_GRID] = {0};
    bool pinned = (pinPos >= 0);

    if (type == COND_AP)
    {
        // a, a+d, a+2d ... (d may be negative so the sequence can also go down)
        int limit = pinned ? 500 : 40;
        for (int d = -4; d <= 4; d++)
        {
            if (d == 0)
                continue;
            for (int a = 1; a <= limit; a++)
            {
                for (int i = 0; i < length; i++)
                    seq[i] = a + i * d;
                count = tryAddProgression(type, seq, length, limit, pinPos, pinVal, out, count);
            }
        }
    }
    else if (type == COND_GP)
    {
        // a, a*q, a*q^2 ... with a whole-number ratio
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
                count = tryAddProgression(type, seq, length, 500, pinPos, pinVal, out, count);
            }
        }
    }
    else if (type == COND_HP)
    {
        // reciprocals of an AP: if t is an AP, then M/t (M = lcm of the terms) is a whole-number HP
        int limit = pinned ? 500 : 420;
        for (int d = -3; d <= 3; d++)
        {
            if (d == 0)
                continue;
            for (int a = 1; a <= 14; a++)
            {
                int terms[MAX_GRID] = {0};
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
                count = tryAddProgression(type, seq, length, limit, pinPos, pinVal, out, count);
            }
        }
    }

    return count;
}

// writes a sequence into a row / column of the solution and marks the whole line as the condition
void applyProgression(Level &level, int clueIndex, ConditionType type, const int seq[])
{
    int size = level.size;
    LineClue &clue = level.clues[clueIndex];

    clue.type = type;
    clue.target = 0;

    for (int i = 0; i < size; i++)
    {
        int r, c;
        lineCell(size, clueIndex, i, r, c);
        level.solution[r][c] = seq[i];
        clue.mask[r][c] = 1;
    }
}

// Tries AP, GP and HP (starting from a random one) on a single row / column.
// Returns true if one was placed.
bool placeOneProgression(Level &level, int clueIndex, int pinPos, int pinVal)
{
    static int candidates[MAX_CANDIDATES][MAX_GRID];   // static: too big to sit comfortably on the stack
    const ConditionType types[3] = {COND_AP, COND_GP, COND_HP};

    int start = pickIndex(3);
    for (int t = 0; t < 3; t++)
    {
        ConditionType type = types[(start + t) % 3];
        int count = collectProgressions(type, level.size, pinPos, pinVal, candidates);
        if (count > 0)
        {
            applyProgression(level, clueIndex, type, candidates[pickIndex(count)]);
            return true;
        }
    }
    return false;
}

// Intermediate: one column and a couple of rows become AP / GP / HP lines.
// The column is made first, then every progression row is fitted through the box where it crosses that column.
void placeProgressions(Level &level)
{
    int size = level.size;

    int progressionColumn = pickIndex(size);
    bool columnPlaced = placeOneProgression(level, size + progressionColumn, -1, 0);

    int rowsWanted = size / 2; // 2 rows on the 5x5 grid
    int rowsPlaced = 0;

    for (int attempt = 0; attempt < 60 && rowsPlaced < rowsWanted; attempt++)
    {
        int row = pickIndex(size);
        if (level.clues[row].type != COND_NONE)
            continue;

        int pinPos = columnPlaced ? progressionColumn : -1;
        int pinVal = columnPlaced ? level.solution[row][progressionColumn] : 0;

        if (placeOneProgression(level, row, pinPos, pinVal))
            rowsPlaced++;
    }
}

// Every kind of condition keeps a list of (start, length) places where it fits in a line.
// slot 0 = sum, 1 = multiply, 2 = division, 3 = subtraction
const int MAX_OPTIONS = 2 * MAX_GRID;

void addOption(int optStart[][MAX_OPTIONS], int optLength[][MAX_OPTIONS], int optCount[], int slot, int start, int length)
{
    optStart[slot][optCount[slot]] = start;
    optLength[slot][optCount[slot]] = length;
    optCount[slot]++;
}

// Gives a row / column one of: sum, multiplication, division, subtraction.
// Only conditions that really work for the numbers in that line are allowed.
void chooseArithmeticClue(Level &level, int clueIndex)
{
    int size = level.size;
    int v[MAX_GRID] = {0};
    for (int i = 0; i < size; i++)
    {
        int r, c;
        lineCell(size, clueIndex, i, r, c);
        v[i] = level.solution[r][c];
    }

    int optStart[4][MAX_OPTIONS];
    int optLength[4][MAX_OPTIONS];
    int optCount[4] = {0, 0, 0, 0};

    // sum always uses the whole line
    addOption(optStart, optLength, optCount, 0, 0, size);

    for (int start = 0; start < size; start++)
    {
        // multiplication of 2 or 3 neighbouring boxes (kept small so it stays friendly)
        for (int len = 2; len <= 3 && start + len <= size; len++)
        {
            int product = 1;
            for (int k = 0; k < len; k++)
                product *= v[start + k];
            if (product <= 400)
                addOption(optStart, optLength, optCount, 1, start, len);
        }

        if (start + 2 <= size)
        {
            int a = v[start];
            int b = v[start + 1];

            // division: exact, and the answer is at least 2
            if (b != 0 && a % b == 0 && a / b >= 2)
                addOption(optStart, optLength, optCount, 2, start, 2);

            // subtraction: first minus second, never negative or zero
            if (a > b)
                addOption(optStart, optLength, optCount, 3, start, 2);
        }
    }

    // pick one of the possible kinds first (so sum doesn't drown out the others), then a place for it
    int usable[4];
    int usableCount = 0;
    for (int s = 0; s < 4; s++)
        if (optCount[s] > 0)
            usable[usableCount++] = s;

    int slot = usable[pickIndex(usableCount)];
    int pick = pickIndex(optCount[slot]);
    int segStart = optStart[slot][pick];
    int segLength = optLength[slot][pick];

    LineClue &clue = level.clues[clueIndex];
    for (int k = 0; k < segLength; k++)
    {
        int r, c;
        lineCell(size, clueIndex, segStart + k, r, c);
        clue.mask[r][c] = 1;
    }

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

// selects the first box the player still has to fill, or (-1, -1) if there is none
void selectFirstHidden(Level &level)
{
    level.selectedRow = -1;
    level.selectedCol = -1;

    for (int r = 0; r < level.size; r++)
    {
        for (int c = 0; c < level.size; c++)
        {
            if (level.hidden[r][c])
            {
                level.selectedRow = r;
                level.selectedCol = c;
                return;
            }
        }
    }
}

void generateLevel(Level &level, const string &difficulty)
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
        level.selectedRow = -1;
        level.selectedCol = -1;
        level.hintsLeft = 3;

        // 1) random numbers for the whole grid
        for (int r = 0; r < size; r++)
        {
            for (int c = 0; c < size; c++)
            {
                level.solution[r][c] = randomValue(maxValue);
                level.entered[r][c] = -1;
            }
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
        for (int r = 0; r < size; r++)
        {
            for (int c = 0; c < size; c++)
            {
                bool covered = false;
                for (int k = 0; k < 2 * size; k++)
                    if (level.clues[k].mask[r][c])
                        covered = true;

                if (level.hidden[r][c] && !covered)
                    level.hidden[r][c] = 0;

                if (level.hidden[r][c])
                    hiddenCount++;
            }
        }

        if (hiddenCount >= 2)
            break;
    }

    selectFirstHidden(level);
    level.solved = levelComplete(level);
}


// Checking answers

bool lineSatisfied(const Level &level, int clueIndex)
{
    int size = level.size;
    const LineClue &clue = level.clues[clueIndex];

    // The condition functions take plain int arrays, so give them copies
    int mask[MAX_GRID][MAX_GRID];
    int values[MAX_GRID][MAX_GRID];
    int none[MAX_GRID][MAX_GRID] = {{0}};

    for (int r = 0; r < MAX_GRID; r++)
    {
        for (int c = 0; c < MAX_GRID; c++)
        {
            mask[r][c] = clue.mask[r][c];
            values[r][c] = level.hidden[r][c] ? level.entered[r][c] : level.solution[r][c];

            // a box in this condition that is still empty means the line can't be satisfied yet
            if (mask[r][c] && level.hidden[r][c] && level.entered[r][c] < 0)
                return false;
        }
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
        for (int r = 0; r < size; r++)
        {
            for (int c = 0; c < size; c++)
            {
                if (mask[r][c])
                {
                    if (taken == 0) first = values[r][c];
                    else second = values[r][c];
                    taken++;
                }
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

    case COND_NONE:
        break;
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


// Player actions (the GUI calls these)

void enterDigit(Level &level, int digit)
{
    int r = level.selectedRow;
    int c = level.selectedCol;
    if (level.solved || r < 0 || !level.hidden[r][c])
        return;

    int current = level.entered[r][c];
    int next = (current < 0) ? digit : current * 10 + digit;

    if (next > 999)
        return;

    level.entered[r][c] = next;
    level.solved = levelComplete(level);
    if (level.solved)
    {
        level.selectedRow = -1;
        level.selectedCol = -1;
    }
}

void eraseDigit(Level &level)
{
    int r = level.selectedRow;
    int c = level.selectedCol;
    if (level.solved || r < 0 || !level.hidden[r][c])
        return;

    int current = level.entered[r][c];
    if (current < 0)
        return;

    level.entered[r][c] = (current < 10) ? -1 : current / 10;
}

// moves the selection in a direction, skipping boxes that are already shown
void moveSelection(Level &level, int rowStep, int colStep)
{
    int size = level.size;
    if (level.solved || level.selectedRow < 0)
        return;

    int row = level.selectedRow + rowStep;
    int col = level.selectedCol + colStep;

    while (row >= 0 && row < size && col >= 0 && col < size)
    {
        if (level.hidden[row][col])
        {
            level.selectedRow = row;
            level.selectedCol = col;
            return;
        }
        row += rowStep;
        col += colStep;
    }
}

// Enter / Tab: jump to the next box the player has to fill (row by row, wrapping around)
void selectNextHidden(Level &level)
{
    int size = level.size;
    int total = size * size;
    int current = (level.selectedRow < 0) ? -1 : level.selectedRow * size + level.selectedCol;

    for (int step = 1; step <= total; step++)
    {
        int i = (current + step) % total;
        int r = i / size;
        int c = i % size;
        if (level.hidden[r][c])
        {
            level.selectedRow = r;
            level.selectedCol = c;
            return;
        }
    }
}

bool useHint(Level &level)
{
    if (level.solved || level.hintsLeft <= 0)
        return false;

    int size = level.size;
    int tr = level.selectedRow;
    int tc = level.selectedCol;

    // reveal the selected box, or a random hidden one if nothing is selected
    if (tr < 0 || !level.hidden[tr][tc])
    {
        int optRow[MAX_CELLS];
        int optCol[MAX_CELLS];
        int optionCount = 0;
        for (int r = 0; r < size; r++)
        {
            for (int c = 0; c < size; c++)
            {
                if (level.hidden[r][c])
                {
                    optRow[optionCount] = r;
                    optCol[optionCount] = c;
                    optionCount++;
                }
            }
        }

        if (optionCount == 0)
            return false;

        int pick = pickIndex(optionCount);
        tr = optRow[pick];
        tc = optCol[pick];
    }

    level.hidden[tr][tc] = 0;
    level.hinted[tr][tc] = 1;
    level.entered[tr][tc] = -1;
    level.hintsLeft--;

    // the revealed box can't stay selected, move on to the first one that is still hidden
    if (level.selectedRow == tr && level.selectedCol == tc)
        selectFirstHidden(level);

    level.solved = levelComplete(level);
    if (level.solved)
    {
        level.selectedRow = -1;
        level.selectedCol = -1;
    }

    return true;
}