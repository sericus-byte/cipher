#include <algorithm>
#include <cmath>
#include "gui.h"
#include "latex_view.h"
using namespace std;

// ---------------------------------------------------------------- general pieces

bool isHovered(Rectangle area)
{
    return CheckCollisionPointRec(GetMousePosition(), area);
}

bool isClicked(Rectangle area)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && isHovered(area);
}

// a flat rectangle with slightly rounded corners and an optional border
void drawBox(Rectangle r, float radius, Color fill, Color border, float borderWidth)
{
    float round = min(1.0f, 2 * radius / min(r.width, r.height));
    DrawRectangleRounded(r, round, 8, fill);

    if (borderWidth > 0) // raylib draws the outline outwards, so shrink first to keep the size
        DrawRectangleRoundedLinesEx({r.x + borderWidth, r.y + borderWidth, r.width - 2 * borderWidth,
                                     r.height - 2 * borderWidth}, round, 8, borderWidth, border);
}

string boldText(const string &text)
{
    return "\\textsf{\\textbf{" + text + "}}";
}

void drawButton(Rectangle r, const string &label, int fontSize, bool filled, bool enabled)
{
    bool hovered = enabled && isHovered(r);
    Color fill = filled ? (hovered ? Color{60, 61, 64, 255} : Theme::ink) : (hovered ? Theme::given : WHITE);
    Color text = filled ? WHITE : (enabled ? Theme::ink : Color{150, 152, 156, 255});

    drawBox(r, r.height / 2, fill, filled ? fill : Theme::line, 2);
    drawLatex(boldText(label), r, fontSize, text);
}

void drawCenteredLatex(const string &code, float y, int fontSize, Color color)
{
    drawLatex(code, {40, y - fontSize * 2.0f, SCREEN_W - 80.0f, fontSize * 4.0f}, fontSize, color);
}

// ---------------------------------------------------------------- layout of the puzzle screen

struct GridLayout
{
    float cell, gap, startX, startY, width;
};

const float BADGE_GAP = 14;
const float ROW_BADGE_W = 112;
const float BADGE_H = 68;

GridLayout computeLayout(int size)
{
    GridLayout g;
    g.gap = 6;

    if (size > 5) // Hard: the grid takes the left side, the cards go on the right
    {
        g.cell = 72;
        g.width = size * g.cell + (size - 1) * g.gap;
        g.startX = 50;
        g.startY = 86;
        return g;
    }
    g.cell = min(96.0f, (384 - (size - 1) * g.gap) / size);
    g.width = size * g.cell + (size - 1) * g.gap;
    g.startX = (SCREEN_W - g.width - BADGE_GAP - ROW_BADGE_W) / 2;
    g.startY = 84 + (466 - g.width - BADGE_GAP - BADGE_H) / 2;
    return g;
}

Rectangle cellRect(const GridLayout &g, int row, int col)
{
    return {g.startX + col * (g.cell + g.gap), g.startY + row * (g.cell + g.gap), g.cell, g.cell};
}

// the badge at the end of a row, or under a column
Rectangle badgeRect(const GridLayout &g, int size, int line)
{
    if (line < size)
    {
        Rectangle last = cellRect(g, line, size - 1);
        return {last.x + g.cell + BADGE_GAP, last.y + (g.cell - BADGE_H) / 2, ROW_BADGE_W, BADGE_H};
    }
    Rectangle last = cellRect(g, size - 1, line - size);
    return {last.x, last.y + g.cell + BADGE_GAP, g.cell, BADGE_H};
}

// where the row card and column card go: under the grid, or beside it for Hard
Rectangle conditionCardRect(int size, bool isRow)
{
    if (size > 5)
        return {740, isRow ? 140.0f : 420.0f, 490, 166};
    return {isRow ? 140.0f : 650.0f, 566, 490, 166};
}

// on-screen keys 0..9, then the delete key (number 10)
Rectangle keyRect(int key)
{
    const float width = 58, gap = 8, deleteWidth = 96;
    float startX = (SCREEN_W - 10 * (width + gap) - deleteWidth) / 2;

    if (key == 10)
        return {startX + 10 * (width + gap), 750, deleteWidth, 60};

    int position = (key == 0) ? 9 : key - 1; // 1 2 3 ... 9 0
    return {startX + position * (width + gap), 750, width, 60};
}

// The "active" row and column are those of the selected box.
// Pointing at a badge makes its line active instead.
void findActiveLines(const Puzzle &puzzle, const GridLayout &g, int &activeRow, int &activeColumn)
{
    activeRow = puzzle.selectedRow;
    activeColumn = (puzzle.selectedCol < 0) ? -1 : puzzle.size + puzzle.selectedCol;

    for (int line = 0; line < 2 * puzzle.size; line++)
        if (isHovered(badgeRect(g, puzzle.size, line)))
            (line < puzzle.size ? activeRow : activeColumn) = line;
}

// ---------------------------------------------------------------- animation timers

static double popStarted[MAX_GRID][MAX_GRID]; // when a digit was last typed in each box
static double solvedStarted = -1;             // when the puzzle was solved

// a typed box grows a little and settles back
Rectangle popped(Rectangle r, int row, int col)
{
    double age = GetTime() - popStarted[row][col];
    if (age > 0.12)
        return r;

    float grow = 5 * (float)sin(PI * age / 0.12);
    return {r.x - grow, r.y - grow, r.width + 2 * grow, r.height + 2 * grow};
}

// once solved, the boxes flip one after another: 0 = edge on, 1 = flat
float flipAmount(int row, int col, bool &turnedOver)
{
    double age = GetTime() - solvedStarted - 0.09 * (row + col);
    turnedOver = age > 0.2;
    if (age <= 0 || age >= 0.4)
        return 1;
    return (float)fabs(cos(PI * age / 0.4));
}

// ---------------------------------------------------------------- LaTeX for the clues

// matrix notation: a_{23} is the box in row 2, column 3
string cellName(int row, int col)
{
    return "a_{" + to_string(row + 1) + to_string(col + 1) + "}";
}

// what a box contributes to an equation: its number, or its name while empty
string cellTerm(const Puzzle &puzzle, int row, int col)
{
    int value = shownValue(puzzle.cells[row][col]);
    return (value < 0) ? cellName(row, col) : to_string(value);
}

// the condition of one line written out as mathematics
string clueEquation(const Puzzle &puzzle, int line)
{
    const Clue &clue = puzzle.clues[line];
    string term[MAX_GRID];

    for (int i = 0; i < clue.length; i++)
    {
        int row, col;
        findCell(puzzle.size, line, clue.start + i, row, col);
        term[i] = cellTerm(puzzle, row, col);
    }

    auto join = [&](const string &separator)
    {
        string text = term[0];
        for (int i = 1; i < clue.length; i++)
            text += separator + term[i];
        return text;
    };

    string target = to_string(clue.target);
    string point = to_string(clue.point);

    switch (clue.type)
    {
    case CLUE_SUM:        return join(" + ") + " = " + target;
    case CLUE_PRODUCT:    return join(" \\times ") + " = " + target;
    case CLUE_QUOTIENT:   return "\\dfrac{" + term[0] + "}{" + term[1] + "} = " + target;
    case CLUE_DIFFERENCE: return join(" - ") + " = " + target;
    case CLUE_AP:         return "\\left(" + join(",\\;") + "\\right)\\ \\textrm{is an AP}";
    case CLUE_GP:         return "\\left(" + join(",\\;") + "\\right)\\ \\textrm{is a GP}";
    case CLUE_CONGRUENCE:
        return join(" \\equiv ") + " \\equiv " + target + " \\pmod{" + to_string(clue.modulus) + "}";
    case CLUE_DERIVATIVE:
        return "f(x) = " + term[0] + "x^{2} + " + term[1] + "x, \\quad f'(" + point + ") = " + target;
    case CLUE_INTEGRAL:
        return "\\int_{0}^{" + point + "} \\left(" + term[0] + "x + " + term[1] + "\\right) dx = " + target;
    case CLUE_NONE:       break;
    }
    return "";
}

// a box in a calculus sum: its number (or ?) underlined, with its place in the grid written below
static string labelledBox(const Puzzle &puzzle, int line, int position)
{
    int row, col;
    findCell(puzzle.size, line, position, row, col);
    int value = shownValue(puzzle.cells[row][col]);

    string number = (value >= 0) ? to_string(value) : "?";
    string place = (line < puzzle.size) ? "column " + to_string(col + 1) : "row " + to_string(row + 1);
    return "\\;\\underset{\\textsf{" + place + "}}{\\underline{\\;" + number + "\\;}}\\;";
}

// for calculus: the sum the player really has to work out, e.g. f'(2) = 4 x [box] + 1 x [box]
string workedStep(const Puzzle &puzzle, int line)
{
    const Clue &clue = puzzle.clues[line];

    // f'(x) = 2ax + b, and the integral from 0 to k of (ax + b) is a k^2 / 2 + b k
    bool isDerivative = (clue.type == CLUE_DERIVATIVE);
    int k = clue.point;
    int timesA = isDerivative ? 2 * k : k * k / 2;
    int timesB = isDerivative ? 1 : k;

    string text = isDerivative ? "f'(" + to_string(k) + ") = " : "\\textsf{Area} = ";
    text += to_string(timesA) + " \\times " + labelledBox(puzzle, line, clue.start) + " + " +
            to_string(timesB) + " \\times " + labelledBox(puzzle, line, clue.start + 1);

    // once both boxes are filled, show what they really give
    int row, col;
    findCell(puzzle.size, line, clue.start, row, col);
    int valueA = shownValue(puzzle.cells[row][col]);
    findCell(puzzle.size, line, clue.start + 1, row, col);
    int valueB = shownValue(puzzle.cells[row][col]);

    int result = timesA * valueA + timesB * valueB;
    if (valueA >= 0 && valueB >= 0 && result != clue.target)
        return text + " = " + to_string(result) + " \\neq " + to_string(clue.target);
    return text + " = " + to_string(clue.target);
}

// the name of the topic and its definition
void clueDefinition(ClueType type, string &name, string &definition)
{
    switch (type)
    {
    case CLUE_SUM:
        name = "Summation";
        definition = "\\sum_{i=1}^{n} x_i = x_1 + x_2 + \\cdots + x_n";
        break;
    case CLUE_PRODUCT:
        name = "Product";
        definition = "\\prod_{i=1}^{n} x_i = x_1 \\cdot x_2 \\cdots x_n";
        break;
    case CLUE_QUOTIENT:
        name = "Exact division";
        definition = "\\dfrac{a}{b} = q \\iff a = bq, \\; b \\neq 0";
        break;
    case CLUE_DIFFERENCE:
        name = "Difference";
        definition = "a - b = d \\iff a = b + d";
        break;
    case CLUE_AP:
        name = "Arithmetic progression";
        definition = "\\forall n \\;\\; t_{n+1} - t_n = d";
        break;
    case CLUE_GP:
        name = "Geometric progression";
        definition = "\\forall n \\;\\; \\dfrac{t_{n+1}}{t_n} = r, \\quad r \\neq 0";
        break;
    case CLUE_CONGRUENCE:
        name = "Congruence modulo m";
        definition = "a \\equiv b \\pmod{m} \\iff m \\mid (a - b)";
        break;
    case CLUE_DERIVATIVE:
        name = "Differentiation";
        definition = "\\dfrac{d}{dx}\\, c x^{n} = c n x^{n-1}";
        break;
    case CLUE_INTEGRAL:
        name = "Integration";
        definition = "\\int_{0}^{k} c x^{n} \\, dx = \\dfrac{c \\, k^{n+1}}{n+1}";
        break;
    case CLUE_NONE:
        break;
    }
}

// the two short lines written on a badge
void clueBadgeText(const Clue &clue, string &top, string &bottom)
{
    bottom = boldText(to_string(clue.target));

    switch (clue.type)
    {
    case CLUE_SUM:        top = boldText("sum"); break;
    case CLUE_PRODUCT:    top = boldText("product"); break;
    case CLUE_QUOTIENT:   top = "a \\div b"; break;
    case CLUE_DIFFERENCE: top = "a - b"; break;
    case CLUE_AP:         top = boldText("pattern"); bottom = boldText("AP"); break;
    case CLUE_GP:         top = boldText("pattern"); bottom = boldText("GP"); break;
    case CLUE_CONGRUENCE: top = boldText("mod " + to_string(clue.modulus));
                          bottom = "\\equiv " + boldText(to_string(clue.target)); break;
    case CLUE_DERIVATIVE: top = "f'(" + to_string(clue.point) + ")"; break;
    case CLUE_INTEGRAL:   top = "\\textstyle\\int_{0}^{" + to_string(clue.point) + "}"; break;
    case CLUE_NONE:       top = bottom = ""; break;
    }
}

// ---------------------------------------------------------------- drawing the puzzle

void drawCell(const Puzzle &puzzle, const GridLayout &g, int row, int col, int activeRow, int activeColumn)
{
    const Cell &cell = puzzle.cells[row][col];
    bool inRow = clueUsesCell(puzzle, activeRow, row, col);
    bool inColumn = clueUsesCell(puzzle, activeColumn, row, col);
    bool isSelected = (row == puzzle.selectedRow && col == puzzle.selectedCol);
    int value = shownValue(cell);

    // given boxes are grey, boxes to fill are white; the active lines are tinted
    Color fill = inRow ? Theme::rowTint : inColumn ? Theme::colTint : cell.isHidden ? WHITE : Theme::given;
    Color border = !cell.isHidden ? fill : (value >= 0) ? Color{135, 138, 140, 255} : Theme::line;
    Color text = Theme::ink;
    float borderWidth = 2;

    if (isSelected)
    {
        border = Theme::ink;
        borderWidth = 4;
    }

    Rectangle r = popped(cellRect(g, row, col), row, col);

    if (puzzle.solved)
    {
        bool turnedOver;
        float flip = flipAmount(row, col, turnedOver);
        r.y += r.height * (1 - flip) / 2;
        r.height *= flip;
        if (turnedOver)
        {
            fill = border = Theme::green;
            text = WHITE;
        }
    }

    drawBox(r, 6, fill, border, borderWidth);

    if (value >= 0)
        drawLatex(boldText(to_string(value)), r, (int)(g.cell * 0.42f), text);
    else
        drawLatex(cellName(row, col), r, (int)(g.cell * 0.34f), Theme::grey);

    if (cell.wasHinted && !puzzle.solved) // small mark in the corner
        DrawCircle((int)(r.x + r.width - 11), (int)(r.y + 11), 5, {201, 180, 88, 255});
}

// true when every box of a condition has a number in it, right or wrong
bool isLineFilled(const Puzzle &puzzle, int line)
{
    const Clue &clue = puzzle.clues[line];
    for (int i = 0; i < clue.length; i++)
    {
        int row, col;
        findCell(puzzle.size, line, clue.start + i, row, col);
        if (shownValue(puzzle.cells[row][col]) < 0)
            return false;
    }
    return true;
}

// green = holds, red = all boxes filled but it does not hold
void drawBadge(Rectangle r, const Clue &clue, bool satisfied, bool wrong, bool active, Color tint, Color accent)
{
    Color fill = satisfied ? Theme::green : wrong ? Theme::red : active ? tint : WHITE;
    Color border = satisfied || wrong ? fill : active ? accent : Theme::line;
    if (wrong && active)
        border = accent; // still shows which line is selected
    drawBox(r, 6, fill, border, 2);

    string top, bottom;
    clueBadgeText(clue, top, bottom);

    bool isWord = top.rfind("\\textsf", 0) == 0; // maths symbols are drawn larger than words
    drawLatex(top, {r.x + 3, r.y + 3, r.width - 6, 33}, isWord ? 17 : 22, satisfied || wrong ? WHITE : accent);
    drawLatex(bottom, {r.x + 3, r.y + 36, r.width - 6, 28}, 24, satisfied || wrong ? WHITE : Theme::ink);
}

// one card under the grid: title, equation and definition of a line
void drawConditionCard(const Puzzle &puzzle, int line, Rectangle card, Color tint, Color accent)
{
    drawBox(card, 8, WHITE, Theme::line, 2);
    if (line < 0)
        return;

    drawBox({card.x, card.y, card.width, 38}, 8, tint, tint, 0);

    string name, definition;
    ClueType type = puzzle.clues[line].type;
    clueDefinition(type, name, definition);
    bool isCalculus = (type == CLUE_DERIVATIVE || type == CLUE_INTEGRAL);
    if (isCalculus)
        definition = workedStep(puzzle, line); // easier to follow than the general rule

    string where = (line < puzzle.size) ? "Row " + to_string(line + 1)
                                        : "Column " + to_string(line - puzzle.size + 1);
    bool satisfied = isLineSatisfied(puzzle, line);

    string mark = satisfied ? " \\; \\checkmark" : "";
    Color markColor = accent;
    if (!satisfied && isLineFilled(puzzle, line))
    {
        mark = " \\; \\times \\; " + boldText("not satisfied");
        markColor = Theme::red;
    }

    float x = card.x + 14, width = card.width - 28;

    // say so when the box being typed in plays no part in this condition
    bool unused = puzzle.selectedRow >= 0 && !clueUsesCell(puzzle, line, puzzle.selectedRow, puzzle.selectedCol);
    if (unused)
        name += " (not your box)";

    drawLatex(boldText(where + " : " + name) + mark,
              {x, card.y + 3, width, 32}, 18, markColor);
    drawLatex(clueEquation(puzzle, line), {x, card.y + 42, width, 62}, 28, unused ? Theme::grey : Theme::ink);
    drawLatex(definition, {x, card.y + 104, width, 60}, isCalculus ? 24 : 20,
              isCalculus ? accent : Theme::grey);
}

void drawKeypad(const Puzzle &puzzle)
{
    for (int key = 0; key <= 10; key++)
    {
        Rectangle r = keyRect(key);
        bool usable = !puzzle.solved;
        Color fill = (usable && isHovered(r)) ? Theme::line : Theme::given;
        drawBox(r, 6, fill, fill, 0);
        drawLatex(key == 10 ? boldText("Delete") : boldText(to_string(key)), r, key == 10 ? 18 : 26,
                  usable ? Theme::ink : Theme::grey);
    }
}

void drawPuzzle(const Puzzle &puzzle, int score, bool newBest)
{
    GridLayout g = computeLayout(puzzle.size);
    int activeRow, activeColumn;
    findActiveLines(puzzle, g, activeRow, activeColumn);

    if (!puzzle.solved)
        solvedStarted = -1;
    else if (solvedStarted < 0)
        solvedStarted = GetTime();

    for (int r = 0; r < puzzle.size; r++)
        for (int c = 0; c < puzzle.size; c++)
            drawCell(puzzle, g, r, c, activeRow, activeColumn);

    for (int line = 0; line < 2 * puzzle.size; line++)
    {
        bool isRow = (line < puzzle.size);
        bool satisfied = isLineSatisfied(puzzle, line);
        bool wrong = !satisfied && isLineFilled(puzzle, line);
        drawBadge(badgeRect(g, puzzle.size, line), puzzle.clues[line], satisfied, wrong,
                  line == activeRow || line == activeColumn, isRow ? Theme::rowTint : Theme::colTint,
                  isRow ? Theme::rowInk : Theme::colInk);
    }

    if (puzzle.solved)
    {
        Rectangle done = (puzzle.size > 5) ? Rectangle{740, 280, 490, 166} : Rectangle{290, 566, 700, 166};
        drawBox(done, 8, WHITE, Theme::green, 3);
        drawLatex(boldText("Solved!"), {done.x, done.y + 14, done.width, 50}, 36, Theme::ink);
        drawLatex(boldText("Score: " + to_string(score)), {done.x, done.y + 72, done.width, 40}, 28, Theme::ink);
        drawLatex(newBest ? boldText("New highest score!") : "\\textsf{Every row and column condition holds.}",
                  {done.x + 20, done.y + 120, done.width - 40, 32}, 20, newBest ? Theme::green : Theme::grey);
    }
    else
    {
        drawConditionCard(puzzle, activeRow, conditionCardRect(puzzle.size, true), Theme::rowTint, Theme::rowInk);
        drawConditionCard(puzzle, activeColumn, conditionCardRect(puzzle.size, false), Theme::colTint, Theme::colInk);
    }

    drawKeypad(puzzle);
}

// ---------------------------------------------------------------- mouse and keyboard

void typeDigit(Puzzle &puzzle, int digit)
{
    if (puzzle.selectedRow >= 0)
        popStarted[puzzle.selectedRow][puzzle.selectedCol] = GetTime();
    enterDigit(puzzle, digit);
}

void handlePuzzleInput(Puzzle &puzzle)
{
    int key;
    while ((key = GetCharPressed()) > 0)
        if (key >= '0' && key <= '9')
            typeDigit(puzzle, key - '0');

    if (puzzle.solved)
        return;

    GridLayout g = computeLayout(puzzle.size);
    for (int r = 0; r < puzzle.size; r++)
    {
        for (int c = 0; c < puzzle.size; c++)
        {
            if (puzzle.cells[r][c].isHidden && isClicked(cellRect(g, r, c)))
            {
                puzzle.selectedRow = r;
                puzzle.selectedCol = c;
            }
        }
    }

    for (int digit = 0; digit <= 9; digit++)
        if (isClicked(keyRect(digit)))
            typeDigit(puzzle, digit);

    if (isClicked(keyRect(10)) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
        eraseDigit(puzzle);

    if (IsKeyPressed(KEY_LEFT))  moveSelection(puzzle, 0, -1);
    if (IsKeyPressed(KEY_RIGHT)) moveSelection(puzzle, 0, 1);
    if (IsKeyPressed(KEY_UP))    moveSelection(puzzle, -1, 0);
    if (IsKeyPressed(KEY_DOWN))  moveSelection(puzzle, 1, 0);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_TAB))
        selectNextHidden(puzzle);
}
