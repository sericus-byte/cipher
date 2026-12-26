#pragma once

#include <string>

// What the game remembers after it is closed: the chosen difficulty, the best scores
// and a record of every solved puzzle.

struct SaveData
{
    int lastDifficulty = -1;    // -1 = never chosen
    int bestScore[3] = {0, 0, 0}; // Simple, Intermediate, Hard (0 = no score yet)
};

SaveData loadGame();            // gives the defaults if there is no save file yet
void saveGame(const SaveData &data);

const int HISTORY_SHOWN = 10; // how many games the Score History screen lists

// one solved puzzle
struct GameRecord
{
    std::string date, time; // "2026-12-26", "13:41"
    int difficulty = 0;
    int seconds = 0;
    int hintsUsed = 0;
    int score = 0;
};

void addToHistory(GameRecord record);          // fills in the date and time itself
int loadHistory(GameRecord recent[HISTORY_SHOWN]); // newest first, returns how many
