#include <string>
#include <raylib.h>
#include <algorithm>
#include <rlgl.h>
#include "functions/functions.h"  // puzzle rules & logic
#include "functions/gui.h"        // GUI, handles drawing the screen & inputs
#include "externalLibraries/latex_view.h" // LaTeX drawing
#include "functions/save.h"       // handling scores & files
using namespace std;

// Different screens of the game
enum GameScreen
{
    MAIN_MENU,
    DIFFICULTY_MENU,
    SCORE_HISTORY,
    HIGHEST_SCORE,
    ABOUT,
    GAME_SCREEN
};

const int MENU_COUNT = 5;
const string menuLabels[MENU_COUNT] = {"Play", "Difficulty", "Score History", "Highest Score Yet", "About"};
const string difficultyLabels[3] = {"Simple", "Intermediate", "Hard"};

// Everything the game needs to remember between frames
struct Game
{
    GameScreen screen = MAIN_MENU;
    SaveData save;               // chosen difficulty and best scores
    string statusMessage;        // red message under the main menu
    Puzzle puzzle;
    double startTime = 0;        // when this puzzle began
    int seconds = 0;             // time spent on it (stops when solved)
    int score = 0;               // 0 until it is solved
    bool newBest = false;
    GameRecord history[HISTORY_SHOWN]; // read when the Score History screen is opened
    int historyCount = 0;
};


// where the buttons are
Rectangle stackedButton(int i, float top);
Rectangle menuButton(int i);
Rectangle difficultyButton(int i);
float barLeft(const Puzzle &puzzle);
float barRight(const Puzzle &puzzle);
Rectangle hintButton(const Puzzle &puzzle);
Rectangle newButton(const Puzzle &puzzle);
Rectangle arrowButton(const Puzzle &puzzle);
Rectangle backButton();

// reacting to the player
void newPuzzle(Game &game, Difficulty difficulty);
void updateScore(Game &game);
void startGame(Game &game);
void updateMainMenu(Game &game);
void update(Game &game);

// drawing
string clockText(int seconds);
void drawHeader(const Game &game);
void drawHighestScore(const SaveData &save);
void drawScoreHistory(const Game &game);
void drawInfoScreen(const string &title, const string &line1, const string &line2);
void draw(const Game &game);



int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI | FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W, SCREEN_H, "Cipher Game, Instigate the nerves of minds.");
    SetTargetFPS(60);
    startLatex();

    Game game;
    game.save = loadGame();

    while (!WindowShouldClose())
    {
        // how much to stretch the game so it fits, and where it starts
        float zoom = min((float)GetScreenWidth() / SCREEN_W, (float)GetScreenHeight() / SCREEN_H);
        float left = (GetScreenWidth() - SCREEN_W * zoom) / 2;
        float top = (GetScreenHeight() - SCREEN_H * zoom) / 2;

        // so clicks still land on the right button
        SetMouseOffset((int)-left, (int)-top);
        SetMouseScale(1 / zoom, 1 / zoom);

        update(game);
        tidyLatexCache();

        BeginDrawing();
        rlPushMatrix();
        rlTranslatef(left, top, 0);
        rlScalef(zoom, zoom, 1);
        draw(game);
        rlPopMatrix();
        EndDrawing();
    }

    stopLatex();
    CloseWindow();
    return 0;
}


Rectangle stackedButton(int i, float top) { return {490, top + i * 72, 300, 56}; }
Rectangle menuButton(int i)               { return stackedButton(i, 300); }
Rectangle difficultyButton(int i)         { return stackedButton(i, 300); }

// The game screen's buttons sit in the top bar, lined up with the edges of what is below.
// The Hard puzzle is wider, so its bar is wider too.
float barLeft(const Puzzle &puzzle)  { return (puzzle.difficulty == HARD) ? 50 : 140; }
float barRight(const Puzzle &puzzle) { return (puzzle.difficulty == HARD) ? 1230 : 1140; }

Rectangle hintButton(const Puzzle &puzzle) { return {barRight(puzzle) - 286, 14, 136, 40}; }
Rectangle newButton(const Puzzle &puzzle)  { return {barRight(puzzle) - 136, 14, 136, 40}; }
Rectangle arrowButton(const Puzzle &puzzle) { return {barLeft(puzzle), 14, 40, 40}; }

Rectangle backButton() { return {490, 600, 300, 56}; } // "Main Menu" on the other screens



void newPuzzle(Game &game, Difficulty difficulty)
{
    generatePuzzle(game.puzzle, difficulty);
    game.startTime = GetTime();
    game.seconds = 0;
    game.score = 0;
    game.newBest = false;
}

// runs every frame: keeps the clock going and records the score when the puzzle is solved
void updateScore(Game &game)
{
    if (game.score > 0)
        return; // already recorded

    const Puzzle &puzzle = game.puzzle;
    game.seconds = (int)(GetTime() - game.startTime);
    if (!puzzle.solved)
        return;

    game.score = calculateScore(puzzle.difficulty, game.seconds, 3 - puzzle.hintsLeft);
    addToHistory({"", "", puzzle.difficulty, game.seconds, 3 - puzzle.hintsLeft, game.score});
    if (game.score > game.save.bestScore[puzzle.difficulty])
    {
        game.save.bestScore[puzzle.difficulty] = game.score;
        game.newBest = true;
        saveGame(game.save);
    }
}

void startGame(Game &game)
{
    if (game.save.lastDifficulty == -1)
        game.statusMessage = "Please select a difficulty first!";
    else
    {
        newPuzzle(game, Difficulty(game.save.lastDifficulty));
        while (GetCharPressed() > 0) {} // throw away keys pressed before the game started
        game.screen = GAME_SCREEN;
        game.statusMessage = "";
    }
}

void updateMainMenu(Game &game)
{
    const GameScreen destination[MENU_COUNT] = {GAME_SCREEN, DIFFICULTY_MENU, SCORE_HISTORY, HIGHEST_SCORE, ABOUT};

    for (int i = 0; i < MENU_COUNT; i++)
    {
        if (!isClicked(menuButton(i)))
            continue;

        if (destination[i] == GAME_SCREEN)
            startGame(game);
        else
        {
            game.screen = destination[i];
            if (game.screen == SCORE_HISTORY)
                game.historyCount = loadHistory(game.history);
            game.statusMessage = "";
        }
        return;
    }
}

void update(Game &game)
{
    if (game.screen == MAIN_MENU)
    {
        updateMainMenu(game);
        return;
    }

    Rectangle back = (game.screen == GAME_SCREEN) ? arrowButton(game.puzzle) : backButton();
    if (isClicked(back))
    {
        game.screen = MAIN_MENU;
    }
    else if (game.screen == DIFFICULTY_MENU)
    {
        for (int i = 0; i < 3; i++)
        {
            if (isClicked(difficultyButton(i)))
            {
                game.save.lastDifficulty = i;
                saveGame(game.save);
            }
        }
    }
    else if (game.screen == GAME_SCREEN)
    {
        handlePuzzleInput(game.puzzle);

        if (isClicked(hintButton(game.puzzle)) || IsKeyPressed(KEY_H))
            useHint(game.puzzle);
        else if (isClicked(newButton(game.puzzle)) || IsKeyPressed(KEY_N))
            newPuzzle(game, game.puzzle.difficulty);

        updateScore(game);
    }
}


// "1:05"
string clockText(int seconds)
{
    return TextFormat("%d{:}%02d", seconds / 60, seconds % 60); // {:} = no extra space around the colon
}

// top bar of the game screen: back arrow, level and time on the left, name in the middle
void drawHeader(const Game &game)
{
    const Puzzle &puzzle = game.puzzle;

    Rectangle back = arrowButton(puzzle);
    Vector2 centre = {back.x + 20, back.y + 20};
    bool hovered = CheckCollisionPointRec(GetMousePosition(), back);
    DrawCircleV(centre, 20, hovered ? Theme::line : Theme::given);
    DrawLineEx({centre.x + 4, centre.y - 8}, {centre.x - 5, centre.y}, 3, Theme::ink); // the arrow
    DrawLineEx({centre.x - 5, centre.y}, {centre.x + 4, centre.y + 8}, 3, Theme::ink);

    drawLatex(boldText(difficultyLabels[puzzle.difficulty]), {back.x + 52, 14, 120, 40}, 18, Theme::ink);
    drawLatex("\\mathsf{" + clockText(game.seconds) + "}", {back.x + 176, 14, 70, 40}, 18, Theme::grey);
    drawCenteredLatex(boldText("CIPHER"), 34, 36, Theme::ink);

    drawButton(hintButton(puzzle), "Hint (" + to_string(puzzle.hintsLeft) + ")", 17, false,
               puzzle.hintsLeft > 0 && !puzzle.solved);
    drawButton(newButton(puzzle), "New Puzzle", 17, puzzle.solved);

    DrawRectangle(0, 68, SCREEN_W, 1, Theme::line);
}

void drawHighestScore(const SaveData &save)
{
    drawCenteredLatex(boldText("Highest Score Yet"), 190, 40, Theme::ink);

    for (int i = 0; i < 3; i++)
    {
        float y = 260 + i * 80;
        DrawRectangleRounded({420, y, 440, 68}, 0.2f, 8, Theme::given);
        drawLatex(boldText(difficultyLabels[i]), {440, y, 200, 68}, 24, Theme::ink);

        int best = save.bestScore[i];
        drawLatex(best ? boldText(to_string(best)) : "\\textsf{No score yet}", {640, y, 200, 68}, best ? 36 : 20,
                  best ? Theme::ink : Theme::grey);
    }

    drawCenteredLatex("\\textsf{Start at 500 (Simple), 1000 (Intermediate) or 2000 (Hard).}", 525, 18, Theme::grey);
    drawCenteredLatex("\\textsf{Each second costs 1 point and each hint costs 100.}", 555, 18, Theme::grey);
}

// the latest solved puzzles, newest at the top
void drawScoreHistory(const Game &game)
{
    drawCenteredLatex(boldText("Score History"), 90, 40, Theme::ink);

    if (game.historyCount == 0)
    {
        drawCenteredLatex("\\textsf{No games yet. Solve a puzzle and it will appear here.}", 340, 22, Theme::grey);
        return;
    }

    const string headings[5] = {"Date", "Level", "Time", "Hints", "Score"};
    const float columnX[6] = {270, 520, 700, 800, 890, 1010}; // left edge of each column, then the right end

    for (int c = 0; c < 5; c++)
        drawLatex(boldText(headings[c]), {columnX[c], 135, columnX[c + 1] - columnX[c], 30}, 18, Theme::grey);

    for (int i = 0; i < game.historyCount; i++)
    {
        const GameRecord &record = game.history[i];
        float y = 172 + i * 41;
        if (i % 2 == 0)
            DrawRectangleRounded({270, y, 740, 38}, 0.25f, 8, Theme::given);

        const string cells[5] = {record.date + " \\quad " + record.time, difficultyLabels[record.difficulty],
                                 clockText(record.seconds), to_string(record.hintsUsed), to_string(record.score)};
        for (int c = 0; c < 5; c++)
            drawLatex("\\textsf{" + cells[c] + "}", {columnX[c], y, columnX[c + 1] - columnX[c], 38}, 18, Theme::ink);
    }
}

// About: a title and two lines
void drawInfoScreen(const string &title, const string &line1, const string &line2)
{
    drawCenteredLatex(boldText(title), 190, 40, Theme::ink);
    drawCenteredLatex("\\textsf{" + line1 + "}", 350, 24, Theme::ink);
    drawCenteredLatex("\\textsf{" + line2 + "}", 410, 24, Theme::grey);
}

void draw(const Game &game)
{
    ClearBackground(WHITE);

    switch (game.screen)
    {
    case MAIN_MENU:
        drawCenteredLatex(boldText("CIPHER"), 160, 72, Theme::ink);
        drawCenteredLatex("\\textsf{Find the missing } a_{ij}", 232, 24, Theme::grey);
        for (int i = 0; i < MENU_COUNT; i++)
            drawButton(menuButton(i), menuLabels[i], 22, i == 0); // only Play is filled
        if (game.save.lastDifficulty != -1)
            drawCenteredLatex("\\textsf{Difficulty: " + difficultyLabels[game.save.lastDifficulty] + "}", 685, 18, Theme::grey);
        if (!game.statusMessage.empty())
            drawCenteredLatex(boldText(game.statusMessage), 730, 20, MAROON);
        break;

    case DIFFICULTY_MENU:
        drawCenteredLatex(boldText("Select Difficulty"), 210, 40, Theme::ink);
        for (int i = 0; i < 3; i++)
            drawButton(difficultyButton(i), difficultyLabels[i], 22, game.save.lastDifficulty == i);
        break;

    case SCORE_HISTORY:
        drawScoreHistory(game);
        break;
    case HIGHEST_SCORE:
        drawHighestScore(game.save);
        break;
    case ABOUT:
        drawInfoScreen("About Cipher Game", "Welcome to Cipher Game!",
                       "I developed it for my FoCP Project, and it's still in progress.");
        break;

    case GAME_SCREEN:
        drawHeader(game);
        drawPuzzle(game.puzzle, game.score, game.newBest);
        break;
    }

    if (game.screen != MAIN_MENU && game.screen != GAME_SCREEN) // the game screen has its arrow
        drawButton(backButton(), "Main Menu", 22, false);
}