#pragma once

// Draws LaTeX in the raylib window, using the cLaTeXMath library.

#include <string>
#include <raylib.h>

void startLatex(); // call once, after InitWindow
void stopLatex();  // call once, before CloseWindow

// Call at the start of every frame (frees old pictures when too many pile up)
void tidyLatexCache();

// Draws `code` centred inside `box`, shrinking it if it does not fit
void drawLatex(const std::string &code, Rectangle box, int fontSize, Color color);
