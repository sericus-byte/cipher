#include "gui.h"
using namespace std;

// Mouse helpers

bool isHovered(Rectangle area)
{
    return CheckCollisionPointRec(GetMousePosition(), area);
}

bool isClicked(Rectangle area)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && isHovered(area);
}

// Small drawing helpers (menus + puzzle both use these)

// soft drop shadow: one translucent rounded rectangle slightly below the shape
void drawShadow(Rectangle r, float roundness)
{
    DrawRectangleRounded({r.x - 2, r.y + 3, r.width + 4, r.height + 4}, roundness, 10, Fade({25, 45, 100, 255}, 0.14));
}

// shrinks the font until the text fits inside maxWidth
int fitFontSize(const string &text, int fontSize, int maxWidth)
{
    while (fontSize > 8 && MeasureText(text.c_str(), fontSize) > maxWidth)
        fontSize--;
    return fontSize;
}

// text centred inside a box (shrinks if it is too wide)
void drawFittedText(const string &text, Rectangle box, int fontSize, Color color)
{
    fontSize = fitFontSize(text, fontSize, (int)box.width - 8);

    int w = MeasureText(text.c_str(), fontSize);
    DrawText(text.c_str(), (int)(box.x + (box.width - w) / 2.0), (int)(box.y + (box.height - fontSize) / 2.0), fontSize, color);
}

void drawCenteredText(const string &text, int y, int fontSize, Color color)
{
    int w = MeasureText(text.c_str(), fontSize);
    DrawText(text.c_str(), (SCREEN_W - w) / 2, y, fontSize, color);
}

void drawTitle(const string &text, int fontSize, int y)
{
    int w = MeasureText(text.c_str(), fontSize);
    int x = (SCREEN_W - w) / 2;

    DrawText(text.c_str(), x + 2, y + 3, fontSize, Fade({25, 45, 100, 255}, 0.16)); // shadow
    DrawText(text.c_str(), x, y, fontSize, Theme::text);
}

void drawButton(Rectangle rect, const string &label, int fontSize, bool active, bool enabled)
{
    const float round = 0.3;

    bool hovered = isHovered(rect);
    bool pressed = enabled && hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    Rectangle b = rect;
    if (pressed)
        b.y += 2; // tiny "push down" feel
    else
        drawShadow(b, round);

    Color base = Theme::button;
    Color rim = Theme::buttonRim;
    if (!enabled)
    {
        base = {190, 200, 214, 255};
        rim = {160, 174, 192, 255};
    }
    else if (hovered || active)
    {
        base = Theme::buttonHover;
    }

    DrawRectangleRounded(b, round, 12, base);
    DrawRectangleRounded({b.x + 3, b.y + 3, b.width - 6, b.height * 0.46f}, 0.5, 10, Fade(WHITE, enabled ? 0.2 : 0.27)); // gloss
    DrawRectangleRoundedLinesEx(b, round, 12, 2.0, rim);

    if (active)
        DrawRectangleRoundedLinesEx({b.x - 4, b.y - 4, b.width + 8, b.height + 8}, round, 12, 2.5, Theme::amber);

    int w = MeasureText(label.c_str(), fontSize);
    int tx = (int)(b.x + (b.width - w) / 2.0);
    int ty = (int)(b.y + (b.height - fontSize) / 2.0);

    DrawText(label.c_str(), tx, ty + 1, fontSize, Fade(BLACK, 0.16)); // soft text shadow
    DrawText(label.c_str(), tx, ty, fontSize, WHITE);
}

// Puzzle layout: where every box and clue badge sits on the screen

struct GridLayout
{
    float cell, gap, startX, startY, gridW;
    float badgeGap, badgeW, badgeH, colBadgeH;
};

GridLayout computeLayout(int size)
{
    GridLayout g;

    g.gap = (size <= 3) ? 14.0 : (size <= 5 ? 10.0 : 8.0);

    float avail = 396.0; // square space the grid may use
    g.cell = (avail - (size - 1) * g.gap) / size;
    if (g.cell > 104.0)
        g.cell = 104.0;

    g.gridW = size * g.cell + (size - 1) * g.gap;

    g.badgeGap = 34.0;                         // room for the board card, then a little air
    g.badgeW = 104.0;                          // clue badges at the end of each row
    g.badgeH = (g.cell < 54.0) ? g.cell : 54.0;
    g.colBadgeH = 46.0;                        // clue badges under each column

    float totalW = g.gridW + g.badgeGap + g.badgeW;
    float totalH = g.gridW + g.badgeGap + g.colBadgeH;

    g.startX = (SCREEN_W - totalW) / 2.0;
    g.startY = 104.0 + (480.0 - totalH) / 2.0;

    return g;
}

// the on-screen rectangle of the box at (row, col)
Rectangle cellRect(const GridLayout &g, int row, int col)
{
    return {g.startX + col * (g.cell + g.gap), g.startY + row * (g.cell + g.gap), g.cell, g.cell};
}

// clueIndex 0..size-1 = the badge at the end of a row, size..2*size-1 = the badge under a column
Rectangle clueRect(const GridLayout &g, int size, int clueIndex)
{
    if (clueIndex < size)
    {
        float y = g.startY + clueIndex * (g.cell + g.gap) + (g.cell - g.badgeH) / 2.0;
        return {g.startX + g.gridW + g.badgeGap, y, g.badgeW, g.badgeH};
    }

    int col = clueIndex - size;
    return {g.startX + col * (g.cell + g.gap), g.startY + g.gridW + g.badgeGap, g.cell, g.colBadgeH};
}

// Which row / column condition is "active"?
//
// The active row is the selected box's row, and the active column is its column.
// Pointing the mouse at a clue badge makes that row / column active instead.

struct ActiveClues
{
    int row = -1;    // clue index of the active row, -1 = none
    int column = -1; // clue index of the active column, -1 = none
};

ActiveClues findActiveClues(const Level &level, const GridLayout &g)
{
    int n = level.size;
    ActiveClues active;

    if (level.selectedRow >= 0)
    {
        active.row = level.selectedRow;
        active.column = n + level.selectedCol;
    }

    for (int c = 0; c < 2 * n; c++)
    {
        if (isHovered(clueRect(g, n, c)))
        {
            if (c < n)
                active.row = c;
            else
                active.column = c;
        }
    }

    return active;
}

// Boxes

const float CELL_ROUND = 0.18;

void drawCell(Rectangle r, int value, bool isHidden, bool selected, bool hinted, bool solved)
{
    drawShadow(r, CELL_ROUND);

    // font size shared by every kind of box
    string text = (value >= 0) ? to_string(value) : "?";
    int fontSize = fitFontSize(text, (int)(r.height * 0.44), (int)r.width - 12);

    if (!isHidden)
    {
        // boxes that are already known: clean white "card" (amber edge = revealed by a hint)
        DrawRectangleRounded(r, CELL_ROUND, 10, Fade(WHITE, 0.98));
        DrawRectangleRoundedLinesEx(r, CELL_ROUND, 10, 1.5, hinted ? Theme::amber : Theme::cardEdge);
        drawFittedText(text, r, fontSize, Theme::navy);
        return;
    }

    // boxes the player fills: glossy blue (turns green once the puzzle is solved)
    Color base = solved ? Theme::green : Theme::buttonHover;
    Color rim = solved ? Theme::deepGreen : Theme::buttonRim;

    DrawRectangleRounded(r, CELL_ROUND, 10, base);
    DrawRectangleRounded({r.x + 3, r.y + 3, r.width - 6, r.height * 0.46f}, 0.5, 10, Fade(WHITE, 0.22)); // gloss
    DrawRectangleRoundedLinesEx(r, CELL_ROUND, 10, 2.0, rim);

    if (value < 0)
    {
        drawFittedText("?", r, fontSize, Fade(WHITE, 0.67));
        return;
    }

    drawFittedText(text, r, fontSize, WHITE);

    // blinking caret so the player sees where they are typing
    if (selected && (int)(GetTime() * 2) % 2 == 0)
    {
        int w = MeasureText(text.c_str(), fontSize);
        DrawRectangle((int)(r.x + (r.width + w) / 2.0) + 3, (int)(r.y + (r.height - fontSize) / 2.0), 2, fontSize, WHITE);
    }
}

// amber frame around the box the player is typing in
void drawSelection(Rectangle r)
{
    DrawRectangleRoundedLinesEx({r.x - 4, r.y - 4, r.width + 8, r.height + 8}, CELL_ROUND, 10, 3.0, Theme::amber);
}

// Highlighting the active conditions
//
//  1. Boxes that are NOT used by the active row / column condition are faded out.
//  2. Boxes that ARE used get a coloured dot:
//        violet dot, top-left  = used by the row condition
//        orange dot, top-right = used by the column condition
//  3. For conditions where the order matters (divide, subtract, AP, GP, HP)
//     the dot carries the order: 1 = first box, 2 = second box, ...
//  4. The hint panel under the grid writes the same condition as an equation.

bool orderMatters(ConditionType type)
{
    return type != COND_SUM && type != COND_MULTIPLY;
}

// is the box at (row, col) used by this clue? (-1 = no clue at all)
bool usedByClue(const Level &level, int clueIndex, int row, int col)
{
    return clueIndex >= 0 && level.clues[clueIndex].mask[row][col];
}

void fadeUnusedBoxes(const Level &level, const GridLayout &g, const ActiveClues &active)
{
    if (active.row < 0 && active.column < 0)
        return; // nothing highlighted (e.g. puzzle solved), so nothing to fade

    for (int r = 0; r < level.size; r++)
    {
        for (int c = 0; c < level.size; c++)
        {
            bool used = usedByClue(level, active.row, r, c) || usedByClue(level, active.column, r, c);
            bool isSelected = (r == level.selectedRow && c == level.selectedCol);
            if (!used && !isSelected)
                DrawRectangleRounded(cellRect(g, r, c), CELL_ROUND, 10, Fade({244, 247, 252, 255}, 0.68));
        }
    }
}

void drawDot(Vector2 center, float radius, Color color, int order)
{
    DrawCircleV(center, radius + 2, WHITE); // white rim so the dot stands out on blue and on white boxes
    DrawCircleV(center, radius, color);

    if (order > 0)
    {
        string text = to_string(order);
        int fontSize = (int)(radius * 1.4);
        DrawText(text.c_str(), (int)(center.x - MeasureText(text.c_str(), fontSize) / 2.0), (int)(center.y - fontSize / 2.0), fontSize, WHITE);
    }
}

// one dot on every box that the clue uses (numbered in row-by-row order)
void drawDots(const Level &level, const GridLayout &g, int clueIndex, Color color, bool atRight)
{
    if (clueIndex < 0)
        return;

    const LineClue &clue = level.clues[clueIndex];
    int order = 0;

    for (int row = 0; row < level.size; row++)
    {
        for (int col = 0; col < level.size; col++)
        {
            if (!clue.mask[row][col])
                continue;
            order++;

            Rectangle r = cellRect(g, row, col);
            float radius = r.width * 0.12;
            if (radius < 8.0)  radius = 8.0;
            if (radius > 12.0) radius = 12.0;

            float x = atRight ? r.x + r.width - radius - 6 : r.x + radius + 6;
            drawDot({x, r.y + radius + 6}, radius, color, orderMatters(clue.type) ? order : 0);
        }
    }
}

// Clue badges (end of every row, under every column)

void clueTexts(const LineClue &clue, string &top, string &big)
{
    big = to_string(clue.target);

    switch (clue.type)
    {
    case COND_SUM:         top = "SUM";      break;
    case COND_MULTIPLY:    top = "MULTIPLY"; break;
    case COND_DIVISION:    top = "DIVIDE";   break;
    case COND_SUBTRACTION: top = "SUBTRACT"; break;
    case COND_AP:          top = "PATTERN"; big = "AP"; break;
    case COND_GP:          top = "PATTERN"; big = "GP"; break;
    case COND_HP:          top = "PATTERN"; big = "HP"; break;
    case COND_NONE:        top = "";        big = "";   break;
    }
}

void drawBadge(Rectangle r, const LineClue &clue, bool satisfied, bool highlighted, Color accent)
{
    const float round = 0.3;

    drawShadow(r, round);

    DrawRectangleRounded(r, round, 10, satisfied ? Theme::green : Fade(WHITE, 0.94));

    Color edge = satisfied ? Theme::deepGreen : (highlighted ? accent : Theme::cardEdge);
    DrawRectangleRoundedLinesEx(r, round, 10, highlighted ? 3.0 : 1.5, edge);

    string top, big;
    clueTexts(clue, top, big);

    drawFittedText(top, {r.x, r.y + 5, r.width, 14}, 12, satisfied ? Fade(WHITE, 0.9) : Theme::muted);
    drawFittedText(big, {r.x, r.y + 18, r.width, r.height - 22}, 22, satisfied ? WHITE : Theme::navy);
}

// Hint panel: the active conditions written out with the numbers currently in the grid

// what a box shows right now: its number, what the player typed, or ?
string boxText(const Level &level, int row, int col)
{
    if (!level.hidden[row][col])
        return to_string(level.solution[row][col]);
    return (level.entered[row][col] < 0) ? "?" : to_string(level.entered[row][col]);
}

// e.g. "? / 1 = 9"   or   "3, ?, 7  ->  AP (same difference)"
string clueEquation(const Level &level, int clueIndex)
{
    const LineClue &clue = level.clues[clueIndex];

    string separator = ", ";
    if (clue.type == COND_SUM)         separator = " + ";
    if (clue.type == COND_MULTIPLY)    separator = " x ";
    if (clue.type == COND_DIVISION)    separator = " / ";
    if (clue.type == COND_SUBTRACTION) separator = " - ";

    // the used boxes, in the order the rules read them (left to right / top to bottom)
    string boxes;
    for (int r = 0; r < level.size; r++)
    {
        for (int c = 0; c < level.size; c++)
        {
            if (!clue.mask[r][c])
                continue;
            if (!boxes.empty())
                boxes += separator;
            boxes += boxText(level, r, c);
        }
    }

    switch (clue.type)
    {
    case COND_AP: return boxes + "  ->  AP (same difference each step)";
    case COND_GP: return boxes + "  ->  GP (same whole-number ratio)";
    case COND_HP: return boxes + "  ->  HP (reciprocals form an AP)";
    default:      return boxes + " = " + to_string(clue.target);
    }
}

// one line of the panel:  (dot) Row 2:  ? x 6 = 24
void drawConditionLine(const Level &level, int clueIndex, Color color, Rectangle panel, float y)
{
    int n = level.size;
    string label = (clueIndex < n) ? "Row " + to_string(clueIndex + 1) + ":"
                                   : "Column " + to_string(clueIndex - n + 1) + ":";
    string equation = clueEquation(level, clueIndex);

    // warn when the selected box has nothing to do with this condition
    string note;
    if (level.selectedRow >= 0 && !level.clues[clueIndex].mask[level.selectedRow][level.selectedCol])
        note = "   (selected box not used here)";

    int fontSize = 17;
    while (fontSize > 10 && MeasureText((label + "  " + equation + note).c_str(), fontSize) > 530)
        fontSize--;

    int x = (int)panel.x + 20;
    DrawCircleV({(float)x + 6, y + fontSize / 2.0f}, 7, color);

    x += 22;
    DrawText(label.c_str(), x, (int)y, fontSize, color);
    x += MeasureText(label.c_str(), fontSize) + 10;
    DrawText(equation.c_str(), x, (int)y, fontSize, Theme::navy);
    x += MeasureText(equation.c_str(), fontSize);
    DrawText(note.c_str(), x, (int)y, fontSize, Theme::muted);
}

void drawHintPanel(const Level &level, const ActiveClues &active)
{
    Rectangle panel = {100, 598, 600, 108};
    drawShadow(panel, 0.12);

    if (level.solved)
    {
        DrawRectangleRounded(panel, 0.12, 10, {220, 252, 231, 245});
        DrawRectangleRoundedLinesEx(panel, 0.12, 10, 2.0, Theme::green);

        drawFittedText("Puzzle solved!", {panel.x, panel.y + 14, panel.width, 34}, 30, Theme::deepGreen);
        drawFittedText("Every row and column condition holds. Press New Puzzle for another one.",
                       {panel.x, panel.y + 58, panel.width, 24}, 17, Theme::navy);
        return;
    }

    DrawRectangleRounded(panel, 0.12, 10, Fade(WHITE, 0.92));
    DrawRectangleRoundedLinesEx(panel, 0.12, 10, 1.5, Theme::cardEdge);

    DrawText("CONDITIONS  (the dots on the grid show which boxes each one uses)", (int)panel.x + 20, (int)panel.y + 10, 12, Theme::muted);

    if (active.row < 0 && active.column < 0)
        DrawText("Click a blue box and type a number to fill it in.", (int)panel.x + 20, (int)panel.y + 38, 17, Theme::navy);

    if (active.row >= 0)
        drawConditionLine(level, active.row, Theme::rowColor, panel, panel.y + 36);

    if (active.column >= 0)
        drawConditionLine(level, active.column, Theme::colColor, panel, panel.y + 62);

    DrawText("Type digits, Backspace erases, arrow keys move, H = hint, N = new puzzle",
             (int)panel.x + 20, (int)panel.y + 88, 12, Theme::muted);
}

// The whole puzzle screen

void drawLevel(const Level &level)
{
    int n = level.size;
    GridLayout g = computeLayout(n);
    ActiveClues active = findActiveClues(level, g);

    // board card behind the grid
    Rectangle card = {g.startX - 20, g.startY - 20, g.gridW + 40, g.gridW + 40};
    drawShadow(card, 0.06);
    DrawRectangleRounded(card, 0.06, 12, Fade(WHITE, 0.59));
    DrawRectangleRoundedLinesEx(card, 0.06, 12, 2.0, Fade(WHITE, 0.9));

    // boxes
    for (int r = 0; r < n; r++)
    {
        for (int c = 0; c < n; c++)
        {
            int value = level.hidden[r][c] ? level.entered[r][c] : level.solution[r][c];
            bool isSelected = (r == level.selectedRow && c == level.selectedCol);
            drawCell(cellRect(g, r, c), value, level.hidden[r][c], isSelected, level.hinted[r][c], level.solved);
        }
    }

    // highlight the active conditions
    fadeUnusedBoxes(level, g, active);
    drawDots(level, g, active.row, Theme::rowColor, false);
    drawDots(level, g, active.column, Theme::colColor, true);

    if (level.selectedRow >= 0)
        drawSelection(cellRect(g, level.selectedRow, level.selectedCol));

    // clue badges at the end of each row and under each column
    for (int c = 0; c < 2 * n; c++)
    {
        Color accent = (c < n) ? Theme::rowColor : Theme::colColor;
        drawBadge(clueRect(g, n, c), level.clues[c], lineSatisfied(level, c), c == active.row || c == active.column, accent);
    }

    drawHintPanel(level, active);
}

// Mouse & keyboard on the puzzle screen

void updateLevelInput(Level &level)
{
    int n = level.size;
    GridLayout g = computeLayout(n);

    // keep the character queue empty even when the puzzle is solved
    int ch;
    while ((ch = GetCharPressed()) > 0)
    {
        if (ch >= '0' && ch <= '9')
            enterDigit(level, ch - '0');
    }

    if (level.solved)
        return;

    // click a blue box to select it
    for (int r = 0; r < n; r++)
    {
        for (int c = 0; c < n; c++)
        {
            if (level.hidden[r][c] && isClicked(cellRect(g, r, c)))
            {
                level.selectedRow = r;
                level.selectedCol = c;
            }
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE))
        eraseDigit(level);

    if (IsKeyPressed(KEY_LEFT))  moveSelection(level, 0, -1);
    if (IsKeyPressed(KEY_RIGHT)) moveSelection(level, 0, 1);
    if (IsKeyPressed(KEY_UP))    moveSelection(level, -1, 0);
    if (IsKeyPressed(KEY_DOWN))  moveSelection(level, 1, 0);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_TAB))
        selectNextHidden(level);
}