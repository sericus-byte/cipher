#pragma once

// Puzzle rules. Nothing in here draws anything.

const int MAX_GRID = 7; // the Hard grid

enum Difficulty
{
    SIMPLE,
    INTERMEDIATE,
    HARD
};

// What a row / column asks the player to satisfy
enum ClueType
{
    CLUE_NONE,
    CLUE_SUM,
    CLUE_PRODUCT,
    CLUE_QUOTIENT,
    CLUE_DIFFERENCE,
    // Intermediate and Hard
    CLUE_AP,
    CLUE_GP,
    // Hard only
    CLUE_CONGRUENCE, // a = b = ... = remainder (mod modulus)
    CLUE_DERIVATIVE, // f(x) = a x^2 + b x,  f'(point) = target
    CLUE_INTEGRAL    // integral from 0 to point of (a x + b) dx = target
};

// A condition on some neighbouring boxes of one row or column
struct Clue
{
    ClueType type = CLUE_NONE;
    int start = 0;   // first box of the line that takes part
    int length = 0;  // how many boxes take part
    int target = 0;  // the result to reach (for congruence: the remainder)
    int modulus = 0; // congruence only
    int point = 0;   // derivative: the x value, integral: the upper limit
};

struct Cell
{
    int answer = 0; // the number the generator put here
    int typed = -1; // what the player typed, -1 = still empty
    bool isHidden = false;
    bool wasHinted = false;
};

// Lines are numbered 0..size-1 for rows and size..2*size-1 for columns
struct Puzzle
{
    Difficulty difficulty = SIMPLE;
    int size = 0;
    Cell cells[MAX_GRID][MAX_GRID];
    Clue clues[2 * MAX_GRID];
    int selectedRow = -1; // -1 when nothing is selected
    int selectedCol = -1;
    int hintsLeft = 3;
    bool solved = false;
};

// The rule itself: do these numbers satisfy the clue?
bool clueHolds(const Clue &clue, const int values[], int count);

// Where box number `position` of a line sits in the grid
void findCell(int size, int line, int position, int &row, int &col);

bool clueUsesCell(const Puzzle &puzzle, int line, int row, int col);
int shownValue(const Cell &cell); // -1 if the box is still empty
bool isLineSatisfied(const Puzzle &puzzle, int line);
bool isPuzzleSolved(const Puzzle &puzzle);

void generatePuzzle(Puzzle &puzzle, Difficulty difficulty);

// Points for a solved puzzle: faster and fewer hints is better
int calculateScore(Difficulty difficulty, int seconds, int hintsUsed);

// Player actions
void enterDigit(Puzzle &puzzle, int digit);
void eraseDigit(Puzzle &puzzle);
void moveSelection(Puzzle &puzzle, int rowStep, int colStep);
void selectNextHidden(Puzzle &puzzle);
void useHint(Puzzle &puzzle);
