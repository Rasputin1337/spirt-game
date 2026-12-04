#include "puzzlelogic.h"
#include <QCoreApplication>
#include <QSet>
#include <QTextStream>

static quint32 mask(const PuzzleLogic &logic)
{
    quint32 result = 0;
    for (int i = 0; i < logic.level().tiles.size(); ++i)
        if (logic.level().tiles[i].closed) result |= quint32(1) << i;
    return result;
}

static bool solve(PuzzleLogic &logic, QSet<quint32> &visited)
{
    if (logic.solved()) return true;
    if (visited.contains(mask(logic))) return false;
    visited.insert(mask(logic));
    for (int i = 0; i < logic.level().tiles.size(); ++i) {
        if (!logic.reason(i).isEmpty()) continue;
        logic.activate(i);
        if (solve(logic, visited)) return true;
        logic.undo();
    }
    return false;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    PuzzleLogic diagonals;
    diagonals.start(1);
    for (int i : {1, 3, 5, 7}) if (!diagonals.activate(i)) return 2;
    if (diagonals.activate(4)) return 3; // Four corners must still block the centre.
    for (int i : {0, 2, 6, 8}) if (!diagonals.activate(i)) return 4;
    if (!diagonals.activate(4) || !diagonals.solved()) return 5;
    diagonals.start(2);
    for (int i : {0, 2, 6, 8}) if (diagonals.activate(i)) return 6;
    if (!diagonals.activate(4) || !diagonals.activate(0)) return 7;
    if (!diagonals.undo() || !diagonals.undo() || diagonals.activate(0)) return 8;
    for (int i = 0; i < PuzzleLogic::levels().size(); ++i) {
        PuzzleLogic logic;
        logic.start(i);
        QSet<quint32> visited;
        if (!solve(logic, visited)) {
            out << "UNSOLVABLE " << i + 1 << ": " << logic.level().name << Qt::endl;
            return 1;
        }
        out << "OK " << i + 1 << ": " << logic.level().name << Qt::endl;
    }
    return 0;
}
