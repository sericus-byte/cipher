#pragma once

// Everything that draws on screen or reads the mouse / keyboard for the puzzle.
// The puzzle rules themselves live in functions.h / functions.cpp.

#include <string>
#include <raylib.h>
#include "functions.h"

constexpr int SCREEN_W = 1024;
constexpr int SCREEN_H = 1920;


namespace Theme
{
    inline const Color background = {252, 250, 245, 255};
    inline const Color text = {30, 34, 40, 255};      // charcoal text on the menus
    inline const Color navy = {30, 41, 59, 255};      // text inside the puzzle
    inline const Color muted = {100, 116, 139, 255};  // small grey text
    inline const Color cardEdge = {203, 213, 225, 255};

    inline const Color button = {96, 165, 250, 255};
    inline const Color buttonHover = {59, 130, 246, 255}; // slightly deeper blue
    inline const Color buttonRim = {37, 99, 235, 255};

    inline const Color amber = {251, 191, 36, 255};   // selected box
    inline const Color green = {34, 197, 94, 255};    // solved
    inline const Color deepGreen = {22, 163, 74, 255};
    inline const Color rowColor = {139, 92, 246, 255}; // violet = the selected row's condition
    inline const Color colColor = {249, 115, 22, 255}; // orange = the selected column's condition
}

// Mouse helpers
bool isHovered(Rectangle area);
bool isClicked(Rectangle area); // left button pressed this frame while over area

// Menus
void drawTitle(const string &text, int fontSize, int y);
void drawCenteredText(const string &text, int y, int fontSize, Color color);
void drawButton(Rectangle rect, const string &label, int fontSize, bool active = false, bool enabled = true);

// Puzzle screen
void updateLevelInput(Level &level); // mouse + keyboard
void drawLevel(const Level &level);
