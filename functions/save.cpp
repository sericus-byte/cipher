#include <ctime>
#include <iomanip>
#include <fstream>
#include <sstream>
#include "save.h"
using namespace std;

// The file holds four numbers: difficulty, then the best Simple, Intermediate and Hard scores.
// SAVE_FILE is set by CMakeLists.txt to cipher_save.txt in the project folder.

SaveData loadGame()
{
    SaveData data;
    ifstream file(SAVE_FILE);
    SaveData read;

    // use the file only if the numbers are there and make sense
    if (file >> read.lastDifficulty >> read.bestScore[0] >> read.bestScore[1] >> read.bestScore[2] &&
        read.lastDifficulty >= -1 && read.lastDifficulty <= 2)
    {
        data = read;
    }

    return data;
}

void saveGame(const SaveData &data)
{
    ofstream file(SAVE_FILE);
    file << data.lastDifficulty << ' ' << data.bestScore[0] << ' ' << data.bestScore[1] << ' ' << data.bestScore[2] << endl;
}

// HISTORY_FILE (also set by CMakeLists.txt) has one solved puzzle per line:
// date  time  difficulty  seconds  hints  score

void addToHistory(GameRecord record)
{
    time_t now = time(nullptr);

    ofstream file(HISTORY_FILE, ios::app); // app = add to the end
    file << put_time(localtime(&now), "%Y-%m-%d %H:%M") << ' ' // If time is needed in 12 hour format %I:%M %p
         << record.difficulty << ' ' << record.seconds << ' ' // localtime() only takes pointer
         << record.hintsUsed << ' ' << record.score << endl;
}

int loadHistory(GameRecord recent[HISTORY_SHOWN])
{
    ifstream file(HISTORY_FILE);
    string line;
    int count = 0;

    while (getline(file, line))
    {
        istringstream words(line);
        GameRecord record;
        if (!(words >> record.date >> record.time >> record.difficulty >> record.seconds >>
              record.hintsUsed >> record.score) ||
            record.difficulty < 0 || record.difficulty > 2)
            continue; // skip a damaged line

        // the newest goes on top, the oldest falls off the bottom
        for (int i = HISTORY_SHOWN - 1; i > 0; i--)
            recent[i] = recent[i - 1];
        recent[0] = record;
        if (count < HISTORY_SHOWN)
            count++;
    }
    return count;
}
