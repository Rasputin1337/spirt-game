#include "puzzlelogic.h"
#include <QCoreApplication>
#include <QTextStream>
#include <QSet>
#include <bitset>
#include <vector>

// Independent reference rules: exhaust all locally legal moves, including
// losing moves, rather than only following the production solver's solution.
struct Reference {
    Level level;
    quint32 full, first = 0, keys = 0;
    std::vector<quint32> adjacent, before;
    std::vector<signed char> winning;
    explicit Reference(const Level &definition) : level(definition),
        full((quint32(1) << level.tiles.size()) - 1),
        adjacent(level.tiles.size()), before(level.tiles.size()), winning(full + 1, -1)
    {
        for (int i = 0; i < level.tiles.size(); ++i) {
            if (level.tiles[i].rule == Rule::MeFirst) first |= quint32(1) << i;
            if (level.tiles[i].rule == Rule::Key) keys |= quint32(1) << i;
            for (int j = 0; j < level.tiles.size(); ++j) {
                if (i != j && qAbs(i / level.columns - j / level.columns) <= 1
                    && qAbs(i % level.columns - j % level.columns) <= 1)
                    adjacent[i] |= quint32(1) << j;
                if (level.tiles[j].rule == Rule::Number && level.tiles[j].value < level.tiles[i].value)
                    before[i] |= quint32(1) << j;
            }
        }
        winning[full] = 1;
    }
    bool allowed(quint32 mask, int index) const
    {
        if (mask & (quint32(1) << index)) return false;
        quint32 neighbors = adjacent[index] & ~mask;
        if (neighbors & first) return false;
        const Tile &tile = level.tiles[index];
        if (tile.rule == Rule::NeighborsFirst && neighbors) return false;
        if (tile.rule == Rule::Number && (before[index] & ~mask)) return false;
        if (tile.rule == Rule::Lock && (keys & ~mask)) return false;
        if (tile.rule == Rule::Exact && int(std::bitset<32>(neighbors).count()) != tile.value) return false;
        if (tile.rule == Rule::Star && mask != (full ^ (quint32(1) << index))) return false;
        return true;
    }
    bool solvable(quint32 mask)
    {
        if (winning[mask] >= 0) return winning[mask];
        for (int i = 0; i < level.tiles.size(); ++i)
            if (allowed(mask, i) && solvable(mask | (quint32(1) << i))) {
                winning[mask] = 1;
                return true;
            }
        winning[mask] = 0;
        return false;
    }
};

static quint32 currentMask(const PuzzleLogic &logic)
{
    quint32 mask = 0;
    for (int i = 0; i < logic.level().tiles.size(); ++i)
        if (logic.level().tiles[i].closed) mask |= quint32(1) << i;
    return mask;
}

static bool explore(PuzzleLogic &logic, Reference &reference, std::vector<bool> &visited,
                    quint64 &states, quint64 &rejected)
{
    const quint32 mask = currentMask(logic);
    if (visited[mask]) return true;
    visited[mask] = true;
    ++states;
    for (int i = 0; i < logic.level().tiles.size(); ++i) {
        const bool local = reference.allowed(mask, i);
        if (logic.reason(i).isEmpty() != local) return false;
        if (!local) continue;
        const bool safe = reference.solvable(mask | (quint32(1) << i));
        if (logic.moveError(i).isEmpty() != safe) return false;
        const int moves = logic.moves();
        if (logic.activate(i) != safe) return false;
        if (safe) {
            if (!explore(logic, reference, visited, states, rejected) || !logic.undo()) return false;
        } else ++rejected;
        if (logic.moves() != moves || currentMask(logic) != mask) return false;
    }
    return true;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    quint64 states = 0, rejected = 0;
    for (int difficulty = 0; difficulty < 3; ++difficulty) {
        PuzzleLogic logic;
        QSet<QString> tasks;
        for (quint32 seed = 0; seed < 7; ++seed) {
            if (!logic.start(difficulty, seed)) return 1;
            tasks.insert(logic.level().name);
            Reference reference(logic.level());
            if (!reference.solvable(0)) return 2;
            std::vector<bool> visited(reference.full + 1);
            if (!explore(logic, reference, visited, states, rejected)) return 3;
        }
        if (tasks.size() != 7) return 5;
    }
    if (!rejected) return 4;
    QTextStream(stdout) << "Checked " << states << " reachable states; rejected " << rejected
                        << " locally legal moves into dead ends across 21 task types." << Qt::endl;
    return 0;
}
