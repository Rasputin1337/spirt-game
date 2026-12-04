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
