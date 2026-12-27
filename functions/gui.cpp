#include <algorithm>
#include <cmath>
#include "gui.h"
#include "latex_view.h"
using namespace std;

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
                                     r.height - 2 * borderWidth},
                                    round, 8, borderWidth, border);
}

string boldText(const string &text)
{
    return "\\textsf{\\textbf{" + text + "}}";
}

void drawButton(Rectangle r, const string &label, int fontSize, bool filled, bool enabled)
{
    bool hovered = enabled && isHovered(r);
    Color fill;
    if (filled)
    {
        if (hovered)
        {
            fill = Color{60, 61, 64, 255};
        }
        else
        {
            fill = Theme::ink;
        }
    }
    else
    {
        if (hovered)
        {
            fill = Theme::given;
        }
        else
        {
            fill = WHITE;
        }
    }

    Color text;
    if (filled)
    {
        text = WHITE;
    }
    else if (enabled)
    {
        text = Theme::ink;
    }
    else
    {
        text = Color{150, 152, 156, 255};
    }

    Color border;
    if (filled)
    {
        border = fill;
    }
    else
    {
        border = Theme::line;
    }

    drawBox(r, r.height / 2, fill, border, 2);
    drawLatex(boldText(label), r, fontSize, text);
}

void drawCenteredLatex(const string &code, float y, int fontSize, Color color)
{
    drawLatex(code, {40, y - fontSize * 2.0f, SCREEN_W - 80.0f, fontSize * 4.0f}, fontSize, color);
}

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
    float x, y;

    if (size > 5) // Hard: the two cards are stacked on the right
    {
        x = 740;

        if (isRow)
            y = 140;
        else
            y = 420;
    }
    else // Simple and Intermediate: the two cards are side by side below the grid
    {
        y = 566;

        if (isRow)
            x = 140;
        else
            x = 650;
    }

    return {x, y, 490, 166};
}

// The "active" row and column are those of the selected box.
// Pointing at a badge makes its line active instead.
void findActiveLines(const Puzzle &puzzle, const GridLayout &g, int &activeRow, int &activeColumn)
{
    activeRow = puzzle.selectedRow;
    if (puzzle.selectedCol < 0)
        activeColumn = -1;
    else
        activeColumn = puzzle.size + puzzle.selectedCol;

    for (int line = 0; line < 2 * puzzle.size; line++)
    {
        if (isHovered(badgeRect(g, puzzle.size, line)))
        {
            if (line < puzzle.size)
                activeRow = line;
            else
                activeColumn = line;
        }
    }
}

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

// matrix notation: a_{23} is the box in row 2, column 3
string cellName(int row, int col)
{
    return "a_{" + to_string(row + 1) + to_string(col + 1) + "}";
}

// what a box contributes to an equation: its number, or its name while empty
string cellTerm(const Puzzle &puzzle, int row, int col)
{
    int value = shownValue(puzzle.cells[row][col]);

    if (value < 0)
        return cellName(row, col);
    else
        return to_string(value);
}

// puts the terms in one line with a separator between them, e.g. 2 + 4 + 6
string joinTerms(const string term[], int count, const string &separator)
{
    string text = term[0];
    for (int i = 1; i < count; i++)
        text += separator + term[i];
    return text;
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

    string target = to_string(clue.target);
    string point = to_string(clue.point);

    switch (clue.type)
    {
    case CLUE_SUM:
        return joinTerms(term, clue.length, " + ") + " = " + target;
    case CLUE_PRODUCT:
        return joinTerms(term, clue.length, " \\times ") + " = " + target;
    case CLUE_QUOTIENT:
        return "\\dfrac{" + term[0] + "}{" + term[1] + "} = " + target;
    case CLUE_DIFFERENCE:
        return joinTerms(term, clue.length, " - ") + " = " + target;
    case CLUE_AP:
        return "\\left(" + joinTerms(term, clue.length, ",\\;") + "\\right)\\ \\textrm{is an AP}";
    case CLUE_GP:
        return "\\left(" + joinTerms(term, clue.length, ",\\;") + "\\right)\\ \\textrm{is a GP}";
    case CLUE_CONGRUENCE:
        return joinTerms(term, clue.length, " \\equiv ") + " \\equiv " + target + " \\pmod{" + to_string(clue.modulus) + "}";
    case CLUE_DERIVATIVE:
        return "f(x) = " + term[0] + "x^{2} + " + term[1] + "x, \\quad f'(" + point + ") = " + target;
    case CLUE_INTEGRAL:
        return "\\int_{0}^{" + point + "} \\left(" + term[0] + "x + " + term[1] + "\\right) dx = " + target;
    case CLUE_NONE:
        break;
    }
    return "";
}

// a box in a calculus sum: its number (or ?) underlined, with its place in the grid written below
static string labelledBox(const Puzzle &puzzle, int line, int position)
{
    int row, col;
    findCell(puzzle.size, line, position, row, col);
    int value = shownValue(puzzle.cells[row][col]);

    string number;
    if (value >= 0)
        number = to_string(value);
    else
        number = "?";

    string place;
    if (line < puzzle.size)
        place = "column " + to_string(col + 1);
    else
        place = "row " + to_string(row + 1);

    return "\\;\\underset{\\textsf{" + place + "}}{\\underline{\\;" + number + "\\;}}\\;";
}

// for calculus: the sum the player really has to work out, e.g. f'(2) = 4 x [box] + 1 x [box]
string workedStep(const Puzzle &puzzle, int line)
{
    const Clue &clue = puzzle.clues[line];
    int k = clue.point;
    int timesA, timesB;
    string text;

    if (clue.type == CLUE_DERIVATIVE) // f'(x) = 2ax + b
    {
        timesA = 2 * k;
        timesB = 1;
        text = "f'(" + to_string(k) + ") = ";
    }
    else // integral from 0 to k of (ax + b)
    {
        timesA = k * k / 2;
        timesB = k;
        text = "\\textsf{Area} = ";
    }

    text += to_string(timesA) + " \\times " + labelledBox(puzzle, line, clue.start) + " + " +
            to_string(timesB) + " \\times " + labelledBox(puzzle, line, clue.start + 1);

    int row, col;
    findCell(puzzle.size, line, clue.start, row, col);
    int valueA = shownValue(puzzle.cells[row][col]);
    findCell(puzzle.size, line, clue.start + 1, row, col);
    int valueB = shownValue(puzzle.cells[row][col]);

    int result = timesA * valueA + timesB * valueB;

    if (valueA >= 0 && valueB >= 0 && result != clue.target) // both filled, but wrong
        text += " = " + to_string(result) + " \\neq " + to_string(clue.target);
    else
        text += " = " + to_string(clue.target);

    return text;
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
    case CLUE_SUM:
        top = boldText("sum");
        break;
    case CLUE_PRODUCT:
        top = boldText("product");
        break;
    case CLUE_QUOTIENT:
        top = "a \\div b";
        break;
    case CLUE_DIFFERENCE:
        top = "a - b";
        break;
    case CLUE_AP:
        top = boldText("pattern");
        bottom = boldText("AP");
        break;
    case CLUE_GP:
        top = boldText("pattern");
        bottom = boldText("GP");
        break;
    case CLUE_CONGRUENCE:
        top = boldText("mod " + to_string(clue.modulus));
        bottom = "\\equiv " + boldText(to_string(clue.target));
        break;
    case CLUE_DERIVATIVE:
        top = "f'(" + to_string(clue.point) + ")";
        break;
    case CLUE_INTEGRAL:
        top = "\\textstyle\\int_{0}^{" + to_string(clue.point) + "}";
        break;
    case CLUE_NONE:
        top = bottom = "";
        break;
    }
}

void drawCell(const Puzzle &puzzle, const GridLayout &g, int row, int col, int activeRow, int activeColumn)
{
    const Cell &cell = puzzle.cells[row][col];
    bool inRow = clueUsesCell(puzzle, activeRow, row, col);
    bool inColumn = clueUsesCell(puzzle, activeColumn, row, col);
    bool isSelected = (row == puzzle.selectedRow && col == puzzle.selectedCol);
    int value = shownValue(cell);

    // given boxes are grey, boxes to fill are white; the active lines are tinted
    Color fill;
    if (inRow)
        fill = Theme::rowTint;
    else if (inColumn)
        fill = Theme::colTint;
    else if (cell.isHidden)
        fill = WHITE;
    else
        fill = Theme::given;

    Color border;
    if (!cell.isHidden)
        border = fill;
    else if (value >= 0)
        border = Color{135, 138, 140, 255};
    else
        border = Theme::line;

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
    Color fill;
    if (satisfied)
        fill = Theme::green;
    else if (wrong)
        fill = Theme::red;
    else if (active)
        fill = tint;
    else
        fill = WHITE;

    Color border;
    if (satisfied || wrong)
        border = fill;
    else if (active)
        border = accent;
    else
        border = Theme::line;

    if (wrong && active)
        border = accent; // still shows which line is selected
    drawBox(r, 6, fill, border, 2);

    string top, bottom;
    clueBadgeText(clue, top, bottom);

    int topSize;
    if (top.rfind("\\textsf", 0) == 0) // words are drawn smaller than maths symbols
        topSize = 17;
    else
        topSize = 22;

    Color topColor, bottomColor;
    if (satisfied || wrong)
    {
        topColor = WHITE;
        bottomColor = WHITE;
    }
    else
    {
        topColor = accent;
        bottomColor = Theme::ink;
    }

    drawLatex(top, {r.x + 3, r.y + 3, r.width - 6, 33}, topSize, topColor);
    drawLatex(bottom, {r.x + 3, r.y + 36, r.width - 6, 28}, 24, bottomColor);
}

// one card under the grid: title, equation and definition of a line
void drawConditionCard(const Puzzle &puzzle, int line, Rectangle card, Color tint, Color accent)
{
    drawBox(card, 8, WHITE, Theme::line, 2);
    if (line < 0) // nothing selected: leave the card empty
        return;

    drawBox({card.x, card.y, card.width, 38}, 8, tint, tint, 0);

    string name, definition;
    ClueType type = puzzle.clues[line].type;
    clueDefinition(type, name, definition);

    int definitionSize = 20;
    Color definitionColor = Theme::grey;
    if (type == CLUE_DERIVATIVE || type == CLUE_INTEGRAL)
    {
        definition = workedStep(puzzle, line); // easier to follow than the general rule
        definitionSize = 24;
        definitionColor = accent;
    }

    string where;
    if (line < puzzle.size)
        where = "Row " + to_string(line + 1);
    else
        where = "Column " + to_string(line - puzzle.size + 1);

    string mark = "";
    Color markColor = accent;
    if (isLineSatisfied(puzzle, line))
        mark = " \\; \\checkmark";
    else if (isLineFilled(puzzle, line))
    {
        mark = " \\; \\times \\; " + boldText("not satisfied");
        markColor = Theme::red;
    }

    // say so when the box being typed in plays no part in this condition
    Color equationColor = Theme::ink;
    if (puzzle.selectedRow >= 0 && !clueUsesCell(puzzle, line, puzzle.selectedRow, puzzle.selectedCol))
    {
        name += " (not your box)";
        equationColor = Theme::grey;
    }

    float x = card.x + 14, width = card.width - 28;

    drawLatex(boldText(where + " : " + name) + mark, {x, card.y + 3, width, 32}, 18, markColor);
    drawLatex(clueEquation(puzzle, line), {x, card.y + 42, width, 62}, 28, equationColor);
    drawLatex(definition, {x, card.y + 104, width, 60}, definitionSize, definitionColor);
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
}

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

    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
        eraseDigit(puzzle);

    if (IsKeyPressed(KEY_LEFT))
        moveSelection(puzzle, 0, -1);
    if (IsKeyPressed(KEY_RIGHT))
        moveSelection(puzzle, 0, 1);
    if (IsKeyPressed(KEY_UP))
        moveSelection(puzzle, -1, 0);
    if (IsKeyPressed(KEY_DOWN))
        moveSelection(puzzle, 1, 0);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_TAB))
        selectNextHidden(puzzle);
}
