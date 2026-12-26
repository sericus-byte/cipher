#include <algorithm> // shuffle, swap
#include <random>
#include "functions.h"
using namespace std;

// The game only deals with whole numbers, so that it is easy to play.

// One random number engine for the whole game, seeded once from the system.
mt19937 randomEngine{random_device{}()};

int randomBetween(int low, int high)
{
    return uniform_int_distribution<int>(low, high)(randomEngine);
}

// ---------------------------------------------------------------- definitions

// Arithmetic progression: a(n+1) - a(n) is the same for every n
bool isArithmetic(const int v[], int count)
{
    for (int i = 2; i < count; i++)
        if (v[i] - v[i - 1] != v[1] - v[0])
            return false;
    return true;
}

// Geometric progression: non-zero terms and a(n+1) / a(n) is the same for every n.
// Cross-multiplied, so ratios like 3/2 work without fractions.
bool isGeometric(const int v[], int count)
{
    for (int i = 0; i < count; i++)
        if (v[i] == 0)
            return false;

    for (int i = 2; i < count; i++)
        if ((long long)v[i] * v[0] != (long long)v[i - 1] * v[1])
            return false;
    return true;
}

// Congruence: a = r (mod m) means that m divides (a - r)
bool allCongruent(const int v[], int count, int remainder, int modulus)
{
    for (int i = 0; i < count; i++)
        if ((v[i] - remainder) % modulus != 0)
            return false;
    return true;
}

// f(x) = a x^2 + b x   gives   f'(x) = 2 a x + b
int derivativeAt(int a, int b, int x)
{
    return 2 * a * x + b;
}

// integral from 0 to k of (a x + b) dx = a k^2 / 2 + b k   (k is always even here)
int integralUpTo(int a, int b, int k)
{
    return a * k * k / 2 + b * k;
}

bool clueHolds(const Clue &clue, const int v[], int count)
{
    int sum = 0, product = 1;
    for (int i = 0; i < count; i++)
    {
        sum += v[i];
        if (clue.type == CLUE_PRODUCT) // only 2 or 3 boxes, long lines would overflow
            product *= v[i];
    }

    switch (clue.type)
    {
    case CLUE_SUM:        return sum == clue.target;
    case CLUE_PRODUCT:    return product == clue.target;
    case CLUE_QUOTIENT:   return v[1] != 0 && v[0] == clue.target * v[1]; // exact division only
    case CLUE_DIFFERENCE: return v[0] - v[1] == clue.target;
    case CLUE_AP:         return isArithmetic(v, count);
    case CLUE_GP:         return isGeometric(v, count);
    case CLUE_CONGRUENCE: return allCongruent(v, count, clue.target, clue.modulus);
    case CLUE_DERIVATIVE: return derivativeAt(v[0], v[1], clue.point) == clue.target;
    case CLUE_INTEGRAL:   return integralUpTo(v[0], v[1], clue.point) == clue.target;
    case CLUE_NONE:       break;
    }
    return false;
}

// ---------------------------------------------------------------- reading the grid

void findCell(int size, int line, int position, int &row, int &col)
{
    bool isRow = (line < size);
    row = isRow ? line : position;
    col = isRow ? position : line - size;
}

bool clueUsesCell(const Puzzle &puzzle, int line, int row, int col)
{
    if (line < 0)
        return false;

    const Clue &clue = puzzle.clues[line];
    bool isRow = (line < puzzle.size);
    bool sameLine = isRow ? (row == line) : (col == line - puzzle.size);
    int position = isRow ? col : row;

    return sameLine && position >= clue.start && position < clue.start + clue.length;
}

int shownValue(const Cell &cell)
{
    return cell.isHidden ? cell.typed : cell.answer;
}

bool isLineSatisfied(const Puzzle &puzzle, int line)
{
    const Clue &clue = puzzle.clues[line];
    int values[MAX_GRID] = {0};

    for (int i = 0; i < clue.length; i++)
    {
        int row, col;
        findCell(puzzle.size, line, clue.start + i, row, col);
        values[i] = shownValue(puzzle.cells[row][col]);
        if (values[i] < 0)
            return false; // an empty box
    }

    return clueHolds(clue, values, clue.length);
}

bool isPuzzleSolved(const Puzzle &puzzle)
{
    for (int line = 0; line < 2 * puzzle.size; line++)
        if (!isLineSatisfied(puzzle, line))
            return false;
    return true;
}

// ---------------------------------------------------------------- generator

// the answers of one whole line
void readLine(const Puzzle &puzzle, int line, int values[])
{
    for (int i = 0; i < puzzle.size; i++)
    {
        int row, col;
        findCell(puzzle.size, line, i, row, col);
        values[i] = puzzle.cells[row][col].answer;
    }
}

// Builds a random progression with small terms, easy to check in your head
void makeProgression(ClueType type, int terms[], int length)
{
    if (type == CLUE_AP)
    {
        int step = randomBetween(1, 3) * (randomBetween(0, 1) ? 1 : -1);
        int first = randomBetween(1, 10);
        if (step < 0)
            first -= step * (length - 1); // keeps every term positive
        for (int i = 0; i < length; i++)
            terms[i] = first + i * step;
    }
    else if (type == CLUE_GP)
    {
        int term = (length > 5) ? 1 : randomBetween(1, 3); // largest term is 64
        for (int i = 0; i < length; i++, term *= 2)
            terms[i] = term;
    }
}

// Writes a progression into a line, but only if it agrees with the boxes already fixed
bool tryPlaceProgression(Puzzle &puzzle, int line, ClueType type, bool fixedCells[][MAX_GRID])
{
    int terms[MAX_GRID];
    makeProgression(type, terms, puzzle.size);

    int row, col;
    for (int i = 0; i < puzzle.size; i++)
    {
        findCell(puzzle.size, line, i, row, col);
        if (fixedCells[row][col] && puzzle.cells[row][col].answer != terms[i])
            return false;
    }

    for (int i = 0; i < puzzle.size; i++)
    {
        findCell(puzzle.size, line, i, row, col);
        puzzle.cells[row][col].answer = terms[i];
        fixedCells[row][col] = true;
    }
    puzzle.clues[line] = {type, 0, puzzle.size};
    return true;
}

// Intermediate and Hard: one column and a few rows become AP / GP lines
void placeProgressions(Puzzle &puzzle)
{
    bool fixedCells[MAX_GRID][MAX_GRID] = {};
    int size = puzzle.size;

    int column = size + randomBetween(0, size - 1);
    tryPlaceProgression(puzzle, column, ClueType(randomBetween(CLUE_AP, CLUE_GP)), fixedCells);

    int rowsPlaced = 0;
    for (int attempt = 0; attempt < 500 && rowsPlaced < size / 2; attempt++)
    {
        int row = randomBetween(0, size - 1);
        if (puzzle.clues[row].type != CLUE_NONE)
            continue;

        if (tryPlaceProgression(puzzle, row, ClueType(randomBetween(CLUE_AP, CLUE_GP)), fixedCells))
            rowsPlaced++;
    }
}

// Tries to give a line a clue of the wanted type, using the numbers already in it.
// Returns false if no group of boxes in the line suits that type.
bool tryMakeClue(Puzzle &puzzle, int line, ClueType type)
{
    int v[MAX_GRID];
    readLine(puzzle, line, v);
    int size = puzzle.size;

    // a sum uses 3 boxes, a product 2 or 3, everything else 2
    int length = (type == CLUE_SUM) ? 3 : (type == CLUE_PRODUCT) ? randomBetween(2, 3) : 2;

    int firstStart = randomBetween(0, size - length);
    for (int t = 0; t <= size - length; t++)
    {
        Clue clue = {type, (firstStart + t) % (size - length + 1), length};
        int a = v[clue.start], b = v[clue.start + 1];
        bool suits = true;

        if (type == CLUE_SUM)
        {
            for (int i = 0; i < length; i++)
                clue.target += v[clue.start + i];
        }
        else if (type == CLUE_PRODUCT)
        {
            clue.target = 1;
            for (int i = 0; i < length; i++)
                clue.target *= v[clue.start + i];
            suits = clue.target <= 100; // keeps the mental maths friendly
        }
        else if (type == CLUE_QUOTIENT)
        {
            suits = a % b == 0 && a / b >= 2;
            clue.target = a / b;
        }
        else if (type == CLUE_DIFFERENCE)
        {
            suits = a > b;
            clue.target = a - b;
        }
        else if (type == CLUE_CONGRUENCE)
        {
            clue.modulus = randomBetween(2, 5);
            while (clue.modulus > 1 && (a - b) % clue.modulus != 0)
                clue.modulus--;
            suits = clue.modulus > 1;
            if (suits)
                clue.target = a % clue.modulus;
        }
        else if (type == CLUE_DERIVATIVE)
        {
            clue.point = randomBetween(1, 2);
            clue.target = derivativeAt(a, b, clue.point);
            suits = a <= 12 && b <= 12;
        }
        else if (type == CLUE_INTEGRAL)
        {
            clue.point = 2; // the integral is then simply 2a + 2b
            clue.target = integralUpTo(a, b, clue.point);
            suits = a <= 12 && b <= 12;
        }

        if (suits)
        {
            puzzle.clues[line] = clue;
            return true;
        }
    }
    return false;
}

// Every line without a clue gets one. Hard is guaranteed at least one
// congruence, one derivative and one integral; returns false if that failed.
bool placeOtherClues(Puzzle &puzzle)
{
    int freeLines[2 * MAX_GRID];
    int freeCount = 0;
    for (int line = 0; line < 2 * puzzle.size; line++)
        if (puzzle.clues[line].type == CLUE_NONE)
            freeLines[freeCount++] = line;

    shuffle(freeLines, freeLines + freeCount, randomEngine);

    const ClueType arithmetic[] = {CLUE_SUM, CLUE_PRODUCT, CLUE_QUOTIENT, CLUE_DIFFERENCE};
    const ClueType newTopics[] = {CLUE_CONGRUENCE, CLUE_DERIVATIVE, CLUE_INTEGRAL};
    bool hard = (puzzle.difficulty == HARD);

    for (int i = 0; i < freeCount; i++)
    {
        int line = freeLines[i];

        if (hard && i < 3)
        {
            if (!tryMakeClue(puzzle, line, newTopics[i]))
                return false;
            continue;
        }

        // try random types until one suits (a sum always does)
        while (true)
        {
            bool useNewTopic = hard && randomBetween(0, 1);
            ClueType type = useNewTopic ? newTopics[randomBetween(0, 2)] : arithmetic[randomBetween(0, 3)];
            if (tryMakeClue(puzzle, line, type))
                break;
        }
    }
    return true;
}

// Can the blanks be worked out one at a time? A blank can be worked out when some clue
// has no other blank left. A congruence allows many numbers, so it only counts for a box
// that no other clue uses.
bool solvableStepByStep(const Puzzle &puzzle)
{
    bool blank[MAX_GRID][MAX_GRID];
    int blanksLeft = 0;
    for (int r = 0; r < puzzle.size; r++)
    {
        for (int c = 0; c < puzzle.size; c++)
        {
            blank[r][c] = puzzle.cells[r][c].isHidden;
            blanksLeft += blank[r][c];
        }
    }

    bool progress = true;
    while (progress)
    {
        progress = false;
        for (int line = 0; line < 2 * puzzle.size; line++)
        {
            const Clue &clue = puzzle.clues[line];
            int count = 0, row = 0, col = 0;
            for (int i = 0; i < clue.length; i++)
            {
                int r, c;
                findCell(puzzle.size, line, clue.start + i, r, c);
                if (blank[r][c])
                {
                    count++;
                    row = r;
                    col = c;
                }
            }
            if (count != 1)
                continue;

            bool usedTwice = clueUsesCell(puzzle, row, row, col) && clueUsesCell(puzzle, puzzle.size + col, row, col);
            if (clue.type == CLUE_CONGRUENCE && usedTwice)
                continue;

            blank[row][col] = false;
            blanksLeft--;
            progress = true;
        }
    }
    return blanksLeft == 0;
}

int countBlanks(const Puzzle &puzzle, int line)
{
    int count = 0;
    for (int r = 0; r < puzzle.size; r++)
        for (int c = 0; c < puzzle.size; c++)
            count += puzzle.cells[r][c].isHidden && clueUsesCell(puzzle, line, r, c);
    return count;
}

// Blanks out boxes: first one for every clue, then more until about 40% are blank.
// Returns false if some clue could not get one.
bool hideCells(Puzzle &puzzle)
{
    int size = puzzle.size;
    int total = size * size;
    int positions[MAX_GRID * MAX_GRID];
    for (int i = 0; i < total; i++)
        positions[i] = i;
    shuffle(positions, positions + total, randomEngine);

    int hiddenCount = 0;
    for (int pass = 0; pass < 2; pass++)
    {
        for (int i = 0; i < total; i++)
        {
            int row = positions[i] / size;
            int col = positions[i] % size;
            Cell &cell = puzzle.cells[row][col];
            bool inRow = clueUsesCell(puzzle, row, row, col);
            bool inColumn = clueUsesCell(puzzle, size + col, row, col);

            bool wanted = (pass == 0) ? (inRow && countBlanks(puzzle, row) == 0) || (inColumn && countBlanks(puzzle, size + col) == 0)
                                      : (inRow || inColumn) && hiddenCount < total * 2 / 5;
            if (cell.isHidden || !wanted)
                continue;

            cell.isHidden = true;
            if (solvableStepByStep(puzzle))
                hiddenCount++;
            else
                cell.isHidden = false; // this one would make it too hard
        }
    }

    for (int line = 0; line < 2 * size; line++)
        if (countBlanks(puzzle, line) == 0)
            return false;
    return true;
}

// selects the first hidden box at or after `from`, wrapping around
void selectHiddenFrom(Puzzle &puzzle, int from)
{
    int total = puzzle.size * puzzle.size;
    for (int step = 0; step < total; step++)
    {
        int i = (from + step) % total;
        if (puzzle.cells[i / puzzle.size][i % puzzle.size].isHidden)
        {
            puzzle.selectedRow = i / puzzle.size;
            puzzle.selectedCol = i % puzzle.size;
            return;
        }
    }
    puzzle.selectedRow = puzzle.selectedCol = -1;
}

void generatePuzzle(Puzzle &puzzle, Difficulty difficulty)
{
    bool ready = false;
    while (!ready)
    {
        puzzle = Puzzle{};
        puzzle.difficulty = difficulty;
        puzzle.size = (difficulty == SIMPLE) ? 3 : (difficulty == INTERMEDIATE) ? 5 : 7;
        int largest = (difficulty == SIMPLE) ? 9 : 10;

        for (int r = 0; r < puzzle.size; r++)
            for (int c = 0; c < puzzle.size; c++)
                puzzle.cells[r][c].answer = randomBetween(1, largest);

        if (difficulty != SIMPLE)
            placeProgressions(puzzle); // these rewrite some lines, so they go first

        ready = placeOtherClues(puzzle) && hideCells(puzzle);
    }

    selectHiddenFrom(puzzle, 0);
}

// ---------------------------------------------------------------- score

// Start from 500 (Simple), 1000 (Intermediate) or 2000 (Hard), lose 1 point per second and 100 per hint.
int calculateScore(Difficulty difficulty, int seconds, int hintsUsed)
{
    int start = (difficulty == SIMPLE) ? 500 : (difficulty == INTERMEDIATE) ? 1000 : 2000;
    return max(50, start - seconds - 100 * hintsUsed); // solving is always worth something
}

// ---------------------------------------------------------------- player actions

// the box being typed in, or nullptr if there is none
Cell *selectedCell(Puzzle &puzzle)
{
    if (puzzle.solved || puzzle.selectedRow < 0)
        return nullptr;
    return &puzzle.cells[puzzle.selectedRow][puzzle.selectedCol];
}

void checkSolved(Puzzle &puzzle)
{
    puzzle.solved = isPuzzleSolved(puzzle);
    if (puzzle.solved)
        puzzle.selectedRow = puzzle.selectedCol = -1;
}

void enterDigit(Puzzle &puzzle, int digit)
{
    Cell *cell = selectedCell(puzzle);
    if (!cell || !cell->isHidden) // a revealed box cannot be typed over
        return;

    int next = (cell->typed < 0) ? digit : cell->typed * 10 + digit;
    if (next <= 999)
    {
        cell->typed = next;
        checkSolved(puzzle);
    }
}

void eraseDigit(Puzzle &puzzle)
{
    Cell *cell = selectedCell(puzzle);
    if (!cell || !cell->isHidden || cell->typed < 0)
        return;

    cell->typed = (cell->typed < 10) ? -1 : cell->typed / 10;
    checkSolved(puzzle);
}

// Arrow keys. Left / Right go through the blanks row by row, Up / Down column by column.
// Both carry on into the next line and wrap around, so every blank can be reached.
void moveSelection(Puzzle &puzzle, int rowStep, int colStep)
{
    if (!selectedCell(puzzle))
        return;

    int size = puzzle.size;
    int total = size * size;
    bool sideways = (colStep != 0);
    int step = rowStep + colStep; // +1 = forwards, -1 = backwards

    int row = puzzle.selectedRow, col = puzzle.selectedCol;
    int i = sideways ? row * size + col : col * size + row;

    do
    {
        i = (i + step + total) % total;
        row = sideways ? i / size : i % size;
        col = sideways ? i % size : i / size;
    } while (!puzzle.cells[row][col].isHidden); // stops at the next blank

    puzzle.selectedRow = row;
    puzzle.selectedCol = col;
}

// Enter / Tab
void selectNextHidden(Puzzle &puzzle)
{
    if (selectedCell(puzzle))
        selectHiddenFrom(puzzle, puzzle.selectedRow * puzzle.size + puzzle.selectedCol + 1);
}

// reveals the selected box, which stays selected so the player can see its value
void useHint(Puzzle &puzzle)
{
    Cell *cell = selectedCell(puzzle);
    if (!cell || puzzle.hintsLeft <= 0)
        return;

    cell->isHidden = false;
    cell->wasHinted = true;
    puzzle.hintsLeft--;
    checkSolved(puzzle);
}
