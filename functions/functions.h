#pragma once

#include <string>


using namespace std;

// Level data (used by simple & intermediate levels)

const int MAX_GRID = 8;
const int MAX_CELLS = MAX_GRID * MAX_GRID;
const int MAX_CLUES = 2 * MAX_GRID; // one per row + one per column

// What a row / column asks the player to satisfy
enum ConditionType
{
    COND_NONE,
    COND_SUM,
    COND_MULTIPLY,
    COND_DIVISION,
    COND_SUBTRACTION,
    COND_AP, // these 3 are for intermediate level
    COND_GP,
    COND_HP
};

struct LineClue
{
    ConditionType type = COND_NONE;
    int target = 0;    // value the answer must equal, not used for ap,hp,gp as their functions only return true/false
    int mask[MAX_GRID][MAX_GRID]; // 1 for every cell that takes part in this condition
};

struct Level
{
    int size;
    int solution[MAX_GRID][MAX_GRID];
    int entered[MAX_GRID][MAX_GRID];
    int hidden[MAX_GRID][MAX_GRID];
    int hinted[MAX_GRID][MAX_GRID];
    int noHidden[MAX_GRID][MAX_GRID];
    LineClue clues[2 * MAX_GRID];
    int selectedRow;                     // -1 when nothing is selected
    int selectedCol;                     // replaces the old flat `selected`
    int hintsLeft;
    bool solved;
};

// no generator

int randomNum(int suggestedLength);
int gridDimensions(const string &difficulty);
void hideCells(int array[], int SIZE);
int sumCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int mulitplyCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int divisionCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int subtractionCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int isAPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int isGPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int isHPCondition(int Boxes[], int BoxesValues[], int Hidden[], int SIZE);
int congruenceModulo(int Boxes[], int BoxesValues[], int Hidden[], int SIZE, int mod);
int modOfNegativeNumbers(int number, int modulo);

//level logic

void generateLevel(Level &level, const string &difficulty); // "simple" or "moderate" (Intermediate)
bool lineSatisfied(const Level &level, int clueIndex);
bool levelComplete(const Level &level);
bool useHint(Level &level);
void enterDigit(Level &level, int digit);
void eraseDigit(Level &level);
void moveSelection(Level &level, int rowStep, int colStep);
void selectNextHidden(Level &level); // Enter / Tab
bool levelComplete(const Level &level);
