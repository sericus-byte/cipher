#include <iostream>
#include <string>
#include <raylib.h>
#include "functions/functions.h" // puzzle logic
#include "functions/gui.h"       // drawing + input
using namespace std;

// Data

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

// The buttons of the main menu, in the order they are shown
enum MenuItem
{
    ITEM_PLAY,
    ITEM_DIFFICULTY,
    ITEM_SCORE_HISTORY,
    ITEM_HIGHEST_SCORE,
    ITEM_ABOUT
};

struct Difficulty
{
    string label; // what the player sees
    string key;   // what generateLevel() understands
};

const string menuItems[5] = {"Play", "Difficulty", "Score History", "Highest Score Yet", "About"};

const Difficulty difficulties[3] = {
    {"Simple", "simple"},
    {"Intermediate", "moderate"},
    {"Hard", "hardcore"},
};

// Everything the game needs to remember between frames
struct Game
{
    GameScreen screen = MAIN_MENU;
    int selectedDifficulty = -1; // index into difficulties, -1 = not chosen yet
    string statusMessage;        // red message under the main menu
    Level level = {};            // the puzzle currently being played
    Texture2D background = {};
};

// Where the buttons are

const float BOX_W = 260.0;
const float BOX_H = 55.0;
const float BOX_SPACING = 20.0;
const float BOX_X = (SCREEN_W - BOX_W) / 2.0;

Rectangle menuButton(int i)       { return {BOX_X, 230.0f + i * (BOX_H + BOX_SPACING), BOX_W, BOX_H}; }
Rectangle difficultyButton(int i) { return {BOX_X, 300.0f + i * (BOX_H + BOX_SPACING), BOX_W, BOX_H}; }

// On the game screen the buttons sit in one row under the puzzle
const Rectangle hintButton = {340.0, 722.0, 160.0, 50.0};
const Rectangle newButton = {520.0, 722.0, 180.0, 50.0};

Rectangle backButton(GameScreen screen)
{
    if (screen == GAME_SCREEN)
        return {100.0, 722.0, 220.0, 50.0};
    return {BOX_X, 600.0, BOX_W, BOX_H};
}

// Update: react to clicks and keys (one function per screen)

void startGame(Game &game)
{
    if (game.selectedDifficulty == -1)
    {
        game.statusMessage = "Please select a difficulty first!";
    }
    else if (game.selectedDifficulty == 2)
    {
        game.statusMessage = "Hard level is coming soon! Try Simple or Intermediate.";
    }
    else
    {
        // builds a fresh puzzle for the chosen difficulty
        generateLevel(game.level, difficulties[game.selectedDifficulty].key);

        while (GetCharPressed() > 0)
        {
        } // throw away keys pressed before the game started

        game.screen = GAME_SCREEN;
        game.statusMessage = "";
    }
}

void updateMainMenu(Game &game)
{
    for (int i = 0; i < 5; i++)
    {
        if (!isClicked(menuButton(i)))
            continue;

        cout << "Clicked: " << menuItems[i] << endl;

        switch (i)
        {
        case ITEM_PLAY:
            startGame(game);
            break;
        case ITEM_DIFFICULTY:
            game.screen = DIFFICULTY_MENU;
            game.statusMessage = "";
            break;
        case ITEM_SCORE_HISTORY:
            game.screen = SCORE_HISTORY;
            break;
        case ITEM_HIGHEST_SCORE:
            game.screen = HIGHEST_SCORE;
            break;
        case ITEM_ABOUT:
            game.screen = ABOUT;
            break;
        }
    }
}

void updateDifficultyMenu(Game &game)
{
    for (int i = 0; i < 3; i++)
    {
        if (isClicked(difficultyButton(i)))
        {
            game.selectedDifficulty = i;
            cout << "Selected Difficulty: " << difficulties[i].label << endl;
        }
    }
}

void updateGameScreen(Game &game)
{
    Level &level = game.level;

    updateLevelInput(level); // typing, arrow keys, clicking boxes

    if (isClicked(hintButton) || IsKeyPressed(KEY_H))
        useHint(level);
    else if (isClicked(newButton) || IsKeyPressed(KEY_N))
        generateLevel(level, difficulties[game.selectedDifficulty].key);
}

void update(Game &game)
{
    switch (game.screen)
    {
    case MAIN_MENU:       updateMainMenu(game);       break;
    case DIFFICULTY_MENU: updateDifficultyMenu(game); break;
    case GAME_SCREEN:     updateGameScreen(game);     break;
    default:              break; // the info screens only have a back button
    }

    // the back button is on every screen except the main menu
    // (on the game screen, Hint / New Puzzle take priority if they were just clicked)
    if (game.screen != MAIN_MENU && isClicked(backButton(game.screen)))
        game.screen = MAIN_MENU;
}

// Draw: one function per screen

void drawBackground(const Game &game)
{
    ClearBackground(Theme::background);

    if (game.background.id != 0)
    {
        DrawTexturePro(game.background,
                       {0, 0, (float)game.background.width, (float)game.background.height},
                       {0, 0, (float)SCREEN_W, (float)SCREEN_H},
                       {0, 0}, 0.0, WHITE);
    }
}

void drawMainMenu(const Game &game)
{
    drawTitle("Cipher GAME", 44, 140);

    for (int i = 0; i < 5; i++)
        drawButton(menuButton(i), menuItems[i], 22);

    drawCenteredText(game.statusMessage, 700, 16, RED);
}

void drawDifficultyMenu(const Game &game)
{
    drawTitle("Select Difficulty", 40, 180);

    for (int i = 0; i < 3; i++)
        drawButton(difficultyButton(i), difficulties[i].label, 22, game.selectedDifficulty == i);

    if (game.selectedDifficulty != -1)
    {
        drawCenteredText("Difficulty Selected:", 555, 20, Theme::text);
        drawCenteredText(difficulties[game.selectedDifficulty].label, 580, 20, Theme::text);
    }
}

// Score history, highest score and about all look the same: a title and two lines
void drawInfoScreen(const string &title, const string &line1, const string &line2)
{
    drawCenteredText(title, 180, 40, Theme::text);
    drawCenteredText(line1, 350, 20, Theme::text);
    drawCenteredText(line2, 400, 20, Theme::text);
}

void drawGameScreen(const Game &game)
{
    const Level &level = game.level;

    drawTitle("Cipher Game", 36, 20);

    string subtitle = difficulties[game.selectedDifficulty].label + "  |  " +
                      to_string(level.size) + " x " + to_string(level.size) + " grid";
    drawCenteredText(subtitle, 62, 18, {71, 85, 105, 255});

    drawLevel(level);

    bool hintUsable = (level.hintsLeft > 0 && !level.solved);
    drawButton(hintButton, TextFormat("Hint (%d)", level.hintsLeft), 20, false, hintUsable);
    drawButton(newButton, "New Puzzle", 20, level.solved);
}

void draw(const Game &game)
{
    drawBackground(game);

    switch (game.screen)
    {
    case MAIN_MENU:
        drawMainMenu(game);
        break;
    case DIFFICULTY_MENU:
        drawDifficultyMenu(game);
        break;
    case SCORE_HISTORY: // (not finished yet)
        drawInfoScreen("Score History", "Your previous scores will appear here.", "No scores recorded yet.");
        break;
    case HIGHEST_SCORE:
        drawInfoScreen("Highest Score Yet", "Your highest score will appear here.", "No high score recorded yet.");
        break;
    case ABOUT:
        drawInfoScreen("About Cipher Game", "Welcome to Cipher Game!",
                       "I developed it for my FoCP Project, and it's still in progress.");
        break;
    case GAME_SCREEN:
        drawGameScreen(game);
        break;
    }

    if (game.screen != MAIN_MENU)
        drawButton(backButton(game.screen), "Back to Main Menu", 18);
}


int main()
{
    InitWindow(SCREEN_W, SCREEN_H, "Cipher Game, Instigate the nerves of minds.");
    SetTargetFPS(60);

    Game game;
    game.background = LoadTexture("resources/background.png");

    while (!WindowShouldClose())
    {
        update(game);

        BeginDrawing();
        draw(game);
        EndDrawing();
    }

    UnloadTexture(game.background);
    CloseWindow();
    return 0;
}
