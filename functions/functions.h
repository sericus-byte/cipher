#pragma once

#include <string>
#include <raylib.h>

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
    int type;            // one of ConditionType
    int target;          // value the answer must equal not used for ap,hp,gp as their functions only return true/false
    int mask[MAX_CELLS]; // 1 for every cell that takes part in this condition
};

struct Level
{
    int size;                 // grid is size x size, square
    int solution[MAX_CELLS];  // the full, correct grid
    int hidden[MAX_CELLS];    // 1 = player has to fill this box
    int entered[MAX_CELLS];   // what the player typed (-1 = still empty)
    int hinted[MAX_CELLS];    // 1 = box was revealed with a hint
    int noHidden[MAX_CELLS];  // all zeros, lets us run the condition functions on a fully visible grid
    LineClue clues[MAX_CLUES]; // 0..size-1 are rows, size..2*size-1 are columns
    int hintsLeft;
    int selected;             // currently selected box (-1 = none)
    bool solved;
};

// no generator

int randomNum(int suggestedLength);
int gridDimensions(string difficulty);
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

void generateLevel(Level &level, string difficulty); // "simple" or "moderate" (Intermediate)
bool lineSatisfied(const Level &level, int clueIndex);
bool levelComplete(const Level &level);
bool useHint(Level &level);
void enterDigit(Level &level, int digit);
void eraseDigit(Level &level);
void moveSelection(Level &level, int rowStep, int colStep);
void updateLevelInput(Level &level, Vector2 mousePos);
string clueDescription(const Level &level, int clueIndex);

//drawing functions

void drawLevel(const Level &level, Vector2 mousePos);
void drawPremiumButton(Rectangle rect, const char *label, int fontSize, bool hovered, bool active, bool enabled = true);
void drawTitleText(const char *text, int fontSize, int y);