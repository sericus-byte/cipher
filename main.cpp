#include <iostream>
#include "functions/functions.h"
#include <cmath>
#include <raylib.h>
using namespace std;

Color stoneOuterColor = {252, 250, 245, 255};
Color rectanglesColor = {96, 165, 250, 255};
Color hoverColor = {59, 130, 246, 255}; // Slightly deeper blue on hover
Color borderColor = {45, 49, 56, 60};   // Subtle dark border
Color textColor = {30, 34, 40, 255};    // High-contrast charcoal text

struct Scores
{
    int MaxScore;
    int TotalScores[10];
    string Difficulty[11]; // at index 0 would be the difficulty of max score
};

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

int main()
{
    const int height = 800;
    const int width = 800;

    InitWindow(width, height, "Cipher Game, Instigate the nerves of minds.");
    SetTargetFPS(60);

    Texture2D bgTexture = LoadTexture("resources/background.png");

    bool gameStarted = false;

    // the puzzle currently being played (filled by generateLevel)
    Level level = {};

    // string difficulty = "simple";

    // Menu configuration
    const char *menuItems[5] = {
        "Play",
        "Difficulty",
        "Score History",
        "Highest Score Yet",
        "About"};

    const char *difficultyItems[3] = {
        "Simple",
        "Intermediate",
        "Hard"};
    const char *difficultyKeys[3] = {
        "simple",
        "moderate",
        "hardcore"};

    Rectangle menuBoxes[5];
    Rectangle difficultyBoxes[3];
    Rectangle backBox;
    Rectangle backBoxMenu;
    Rectangle backBoxGame;
    Rectangle hintBox;
    Rectangle newBox;

    float boxWidth = 260.0;
    float boxHeight = 55.0;
    float spacing = 20.0;
    float startX = (width - boxWidth) / 2.0;
    float startY = 230.0;

    for (int i = 0; i < 5; i++)
    {
        menuBoxes[i] = {
            startX,
            startY + i * (boxHeight + spacing),
            boxWidth,
            boxHeight};
    }

    // Difficulty menu configuration

    for (int i = 0; i < 3; i++)
    {
        difficultyBoxes[i] = {
            startX,
            300.0f + i * (boxHeight + spacing),
            boxWidth,
            boxHeight};
    }

    backBoxMenu = {startX, 600.0f, boxWidth, boxHeight};

    // On the game screen the buttons sit in one row under the puzzle
    backBoxGame = {100.0f, 722.0f, 220.0f, 50.0f};
    hintBox = {340.0f, 722.0f, 160.0f, 50.0f};
    newBox = {520.0f, 722.0f, 180.0f, 50.0f};

    // current screen and chosen difficulty

    GameScreen currentScreen = MAIN_MENU;
    int selectedDifficulty = -1;

    const char *statusMessage = "";

    while (!WindowShouldClose())
    {
        Vector2 mousePos = GetMousePosition();

        backBox = (currentScreen == GAME_SCREEN) ? backBoxGame : backBoxMenu;

        // Handle clicks

        if (currentScreen == MAIN_MENU)
        {
            for (int i = 0; i < 5; i++)
            {
                if (CheckCollisionPointRec(mousePos, menuBoxes[i]) &&
                    IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    cout << "Clicked: " << menuItems[i] << endl;

                    switch (i)
                    {
                    case 0:
                        if (selectedDifficulty == -1)
                        {
                            statusMessage = "Please select a difficulty first!";
                        }
                        else if (selectedDifficulty == 2)
                        {
                            statusMessage = "Hard level is coming soon! Try Simple or Intermediate.";
                        }
                        else
                        {
                            // builds a fresh puzzle for the chosen difficulty
                            generateLevel(level, difficultyKeys[selectedDifficulty]);

                            while (GetCharPressed() > 0)
                            {
                            } // throw away keys pressed before the game started

                            currentScreen = GAME_SCREEN;
                            statusMessage = "";
                        }
                        break;

                    case 1:
                        currentScreen = DIFFICULTY_MENU;
                        statusMessage = "";
                        break;

                    case 2:
                        currentScreen = SCORE_HISTORY;
                        break;

                    case 3:
                        currentScreen = HIGHEST_SCORE;
                        break;

                    case 4:
                        currentScreen = ABOUT;
                        break;
                    }
                }
            }
        }

        // difficulty selection

        else if (currentScreen == DIFFICULTY_MENU)
        {
            for (int i = 0; i < 3; i++)
            {
                if (CheckCollisionPointRec(mousePos, difficultyBoxes[i]) &&
                    IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    selectedDifficulty = i;

                    cout << "Selected Difficulty: "
                         << difficultyItems[i] << endl;
                }
            }

            if (CheckCollisionPointRec(mousePos, backBox) &&
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                currentScreen = MAIN_MENU;
            }
        }

        // the puzzle itself

        else if (currentScreen == GAME_SCREEN)
        {
            updateLevelInput(level, mousePos);

            bool hintClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePos, hintBox);
            bool newClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePos, newBox);

            if (hintClicked || IsKeyPressed(KEY_H))
            {
                useHint(level);
            }
            else if (newClicked || IsKeyPressed(KEY_N))
            {
                generateLevel(level, difficultyKeys[selectedDifficulty]);
            }
            else if (CheckCollisionPointRec(mousePos, backBox) &&
                     IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                currentScreen = MAIN_MENU;
            }
        }

        // back button

        else
        {
            if (CheckCollisionPointRec(mousePos, backBox) &&
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                currentScreen = MAIN_MENU;
            }
        }

        BeginDrawing();

        ClearBackground(stoneOuterColor);

        if (bgTexture.id != 0)
        {
            DrawTexturePro(
                bgTexture,
                {0, 0, (float)bgTexture.width, (float)bgTexture.height},
                {0, 0, (float)width, (float)height},
                {0, 0},
                0.0,
                WHITE);
        }

        // main menu

        if (currentScreen == MAIN_MENU)
        {
            // title page

            drawTitleText("Cipher GAME", 44, 140);

            // menu boxes drawn

            for (int i = 0; i < 5; i++)
            {
                bool isHovered = CheckCollisionPointRec(mousePos, menuBoxes[i]);
                drawPremiumButton(menuBoxes[i], menuItems[i], 22, isHovered, false);
            }

            if (statusMessage[0] != '\0')
            {
                int messageWidth = MeasureText(statusMessage, 16);

                DrawText(statusMessage,
                         (width - messageWidth) / 2,
                         700, 16, RED);
            }
        }

        // difficulty menu

        else if (currentScreen == DIFFICULTY_MENU)
        {
            drawTitleText("Select Difficulty", 40, 180);

            for (int i = 0; i < 3; i++)
            {
                bool isHovered = CheckCollisionPointRec(mousePos, difficultyBoxes[i]);
                drawPremiumButton(difficultyBoxes[i], difficultyItems[i], 22, isHovered, selectedDifficulty == i);
            }

            if (selectedDifficulty != -1)
            {
                const char *selectedText = "Difficulty Selected:";
                int selectedWidth = MeasureText(selectedText, 20);
                int nameWidth = MeasureText(difficultyItems[selectedDifficulty], 20);

                DrawText(selectedText, (width - selectedWidth) / 2, 555, 20, textColor);
                DrawText(difficultyItems[selectedDifficulty],
                         (width - nameWidth) / 2, 580, 20, textColor);
            }
        }

        // score history (not works perfoectly yet)

        else if (currentScreen == SCORE_HISTORY)
        {
            const char *title = "Score History";
            int titleWidth = MeasureText(title, 40);

            DrawText(title, (width - titleWidth) / 2,
                     180, 40, textColor);

            DrawText("Your previous scores will appear here.",
                     175, 350, 20, textColor);

            DrawText("No scores recorded yet.",
                     260, 400, 20, textColor);
        }

        // max score till date

        else if (currentScreen == HIGHEST_SCORE)
        {
            const char *title = "Highest Score Yet";
            int titleWidth = MeasureText(title, 40);

            DrawText(title, (width - titleWidth) / 2,
                     180, 40, textColor);

            DrawText("Your highest score will appear here.",
                     180, 350, 20, textColor);

            DrawText("No high score recorded yet.",
                     250, 400, 20, textColor);
        }

        // Aabout tab

        else if (currentScreen == ABOUT)
        {
            const char *title = "About Cipher Game";
            int titleWidth = MeasureText(title, 40);

            DrawText(title, (width - titleWidth) / 2,
                     180, 40, textColor);

            DrawText("Welcome to Cipher Game!",
                     270, 320, 22, textColor);

            DrawText("I developed it for my FoCP Project, and it's still in progress.",
                     200, 480, 18, textColor);
        }

        else if (currentScreen == GAME_SCREEN)
        {
            drawTitleText("Cipher Game", 36, 20);

            const char *subtitle = TextFormat("%s  |  %d x %d grid",
                                              difficultyItems[selectedDifficulty], level.size, level.size);
            int subtitleWidth = MeasureText(subtitle, 18);
            DrawText(subtitle, (width - subtitleWidth) / 2, 62, 18, {71, 85, 105, 255});

            drawLevel(level, mousePos);

            bool hintUsable = (level.hintsLeft > 0 && !level.solved);

            drawPremiumButton(hintBox, TextFormat("Hint (%d)", level.hintsLeft), 20,
                              CheckCollisionPointRec(mousePos, hintBox), false, hintUsable);
            drawPremiumButton(newBox, "New Puzzle", 20,
                              CheckCollisionPointRec(mousePos, newBox), level.solved);
        }

        // back button for submenu

        if (currentScreen != MAIN_MENU)
        {
            bool isHovered = CheckCollisionPointRec(mousePos, backBox);

            drawPremiumButton(backBox, "Back to Main Menu", 18, isHovered, false);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}