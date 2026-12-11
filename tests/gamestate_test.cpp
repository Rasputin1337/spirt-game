#include "gamestate.h"
#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    for (int difficulty : {1, 0, -3, 5, 100})
        if (GameState::isValidDifficulty(difficulty)) return 1;
    for (int difficulty : {2, 3, 4})
        if (!GameState::isValidDifficulty(difficulty)) return 2;

    GameState state;
    if (state.status() != GameState::Status::Ready
        || state.difficulty() != 2
        || state.cleared() != 0
        || state.tileCount() != 0
        || state.mistakes() != 0
        || state.finishTime() != 0
        || state.bestTime() != 0) return 3;

    QTextStream(stdout) << "Game state: difficulty boundaries and defaults checked." << Qt::endl;
    return 0;
}
