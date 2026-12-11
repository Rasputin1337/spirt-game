#include "gamelogic.h"
#include "gamestate.h"
#include <QCoreApplication>
#include <QTextStream>
#include <algorithm>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);

    GameLogic idle;
    if (idle.getCurrentTargetColor().isValid()) return 1;

    GameLogic logic;
    const QVector<QColor> board = logic.startLevel(2, 0);
    if (board.size() != 8) return 2;

    const QColor &first = board.front();
    if (std::count(board.cbegin(), board.cend(), first) != 4) return 3;
    if (!std::any_of(board.cbegin(), board.cend(), [&first](const QColor &c) { return c != first; })) return 4;

    if (logic.startLevel(1, 0).size() != 0) return 5;
    if (logic.startLevel(5, 0).size() != 0) return 6;
    if (logic.state().status() != GameState::Status::Active
        || logic.state().difficulty() != 2
        || logic.state().tileCount() != 8
        || logic.state().cleared() != 0
        || logic.state().mistakes() != 0) return 7;
    if (!logic.getCurrentTargetColor().isValid()) return 8;

    if (logic.checkClick(Qt::black, 10) != GameLogic::ClickResult::Mistake) return 9;
    if (logic.state().mistakes() != 1) return 10;

    int steps = 0;
    while (logic.state().status() == GameState::Status::Active) {
        const QColor target = logic.getCurrentTargetColor();
        const int remaining = logic.state().tileCount() - logic.state().cleared();
        if (remaining > 1) {
            if (logic.checkClick(target, 100) != GameLogic::ClickResult::Correct) return 11;
        } else if (logic.checkClick(target, 100) != GameLogic::ClickResult::Completed) {
            return 12;
        }
        ++steps;
        if (steps > 100) return 13;
    }
    if (logic.state().status() != GameState::Status::Completed
        || logic.state().finishTime() != 100
        || logic.state().bestTime() != 0) return 14;
    if (logic.checkClick(logic.getCurrentTargetColor(), 100) != GameLogic::ClickResult::Ignored) return 15;
    if (logic.getCurrentTargetColor().isValid()) return 16;

    GameLogic flawless;
    flawless.startLevel(2, 0);
    for (int i = 0; i < flawless.state().tileCount() - 1; ++i)
        if (flawless.checkClick(flawless.getCurrentTargetColor(), 50) != GameLogic::ClickResult::Correct) return 17;
    if (flawless.checkClick(flawless.getCurrentTargetColor(), 50) != GameLogic::ClickResult::NewRecord
        || flawless.state().bestTime() != 50) return 18;
    if (flawless.checkClick(QColor(), 0) != GameLogic::ClickResult::Ignored) return 19;

    GameLogic record;
    record.startLevel(3, 50);
    while (record.state().status() == GameState::Status::Active) {
        if (record.checkClick(record.getCurrentTargetColor(), 50) == GameLogic::ClickResult::Ignored) return 20;
    }
    if (record.state().bestTime() != 50) return 21;

    GameLogic abandoned;
    abandoned.startLevel(2, 0);
    abandoned.abandonRound();
    if (abandoned.state().status() != GameState::Status::Abandoned) return 22;
    if (abandoned.checkClick(abandoned.getCurrentTargetColor(), 10) != GameLogic::ClickResult::Ignored) return 23;
    abandoned.abandonRound();
    if (abandoned.state().status() != GameState::Status::Abandoned) return 24;

    GameLogic zeroTime;
    zeroTime.startLevel(2, 0);
    while (zeroTime.state().status() == GameState::Status::Active)
        zeroTime.checkClick(zeroTime.getCurrentTargetColor(), 0);
    if (zeroTime.state().finishTime() != 1) return 25;

    QTextStream(stdout) << "Game logic: sequence, difficulty, mistakes, completion, records and abandon checked." << Qt::endl;
    return 0;
}
