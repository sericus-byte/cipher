#pragma once

// Everything that draws on screen or reads the mouse / keyboard.
// The puzzle rules live in functions.h, LaTeX drawing in latex_view.h.

#include <string>
#include <raylib.h>
#include "functions.h"
using namespace std;

constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 832;

// Flat, high contrast colours
namespace Theme
{
    inline const Color ink = {18, 18, 19, 255};       // almost black text
    inline const Color grey = {86, 87, 88, 255};      // secondary text, still easy to read
    inline const Color line = {211, 214, 218, 255};   // thin borders
    inline const Color given = {232, 234, 237, 255};  // boxes that came filled in
    inline const Color green = {106, 170, 100, 255};  // satisfied / solved
    inline const Color red = {200, 70, 70, 255};      // filled but wrong
    inline const Color rowTint = {230, 222, 252, 255}; // the row's condition
    inline const Color rowInk = {91, 55, 183, 255};
    inline const Color colTint = {253, 228, 206, 255}; // the column's condition
    inline const Color colInk = {166, 72, 6, 255};
}

bool isClicked(Rectangle area);

// text is written in bold sans-serif
string boldText(const string &text);

// filled = black pill with white text, otherwise white pill with a border
void drawButton(Rectangle area, const string &label, int fontSize, bool filled, bool enabled = true);

// LaTeX drawn centred on the screen with its middle at height y
void drawCenteredLatex(const string &code, float y, int fontSize, Color color);

// Puzzle screen
void handlePuzzleInput(Puzzle &puzzle);
// score and newBest are shown once the puzzle is solved
void drawPuzzle(const Puzzle &puzzle, int score, bool newBest);
