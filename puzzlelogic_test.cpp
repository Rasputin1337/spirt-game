#include "puzzlelogic.h"
#include <QCoreApplication>
#include <QSet>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    for (int i = 0; i < PuzzleLogic::levels().size(); ++i) {
      QSet<QString> variants;
      QSet<QString> tasks;
      for (quint32 seed = 0; seed < 64; ++seed) {
        PuzzleLogic logic;
        if (!logic.start(i, seed)) {
            out << "Generation failed: mode " << i + 1 << ", seed " << seed << Qt::endl;
            return 1;
        }
        const Level initial = logic.level();
        tasks.insert(initial.name);
        if (initial.columns != (i == 0 ? 3 : 4)
            || initial.tiles.size() != (i == 0 ? 9 : 16)) return 14;
        int exactCount = 0;
        for (const Tile &tile : initial.tiles) exactCount += tile.rule == Rule::Exact;
        if ((i == 0 && exactCount != 0) || (i == 1 && exactCount > 1)
            || (i == 2 && exactCount < 2)) return 15;
        QString signature;
        for (const Tile &tile : initial.tiles)
            signature += QString("%1:%2;").arg(int(tile.rule)).arg(tile.value);
        variants.insert(signature);
        const auto solution = logic.solution();
        if (solution.size() != initial.tiles.size() || logic.cleared() != 0) return 2;
        for (int index : solution) {
            // Validate that both yellow rules and exact counts include diagonals.
            const auto &tiles = logic.level().tiles;
            for (int target = 0; target < tiles.size(); ++target) {
                if (tiles[target].closed) continue;
                int open = 0;
                bool blocked = false;
                for (int other = 0; other < tiles.size(); ++other) {
                    if (other == target || tiles[other].closed) continue;
                    const int columns = initial.columns;
                    if (qAbs(other / columns - target / columns) <= 1 && qAbs(other % columns - target % columns) <= 1) {
                        ++open;
                        blocked |= tiles[other].rule == Rule::MeFirst;
                    }
                }
                if (blocked && logic.reason(target).isEmpty()) return 3;
                if (tiles[target].rule == Rule::Exact && open != tiles[target].value
                    && logic.reason(target).isEmpty()) return 4;
                if (tiles[target].rule == Rule::NeighborsFirst && open > 0
                    && logic.reason(target).isEmpty()) return 5;
            }
            if (!logic.activate(index)) return 6;
        }
        if (!logic.solved() || !logic.undo() || logic.solved()) return 7;
        logic.restart();
        if (logic.cleared() != 0 || logic.moves() != 0) return 8;
        for (int j = 0; j < initial.tiles.size(); ++j)
            if (logic.level().tiles[j].rule != initial.tiles[j].rule
                || logic.level().tiles[j].value != initial.tiles[j].value) return 9;
        if (logic.start(-1, seed) || logic.start(3, seed)) return 11;
        if (!logic.start(i, seed)) return 12;
        bool changed = false;
        for (int j = 0; j < initial.tiles.size(); ++j)
            changed |= logic.level().tiles[j].rule != initial.tiles[j].rule
                || logic.level().tiles[j].value != initial.tiles[j].value;
        if (!changed) return 13;
      }
      if (variants.size() < 24 || tasks.size() != 7) return 10;
      PuzzleLogic sequence;
      QString previousName;
      for (int cycle = 0; cycle < 3; ++cycle) {
          QSet<QString> names;
          for (int j = 0; j < 7; ++j) {
              if (!sequence.start(i, quint32(cycle * 7 + j))) return 16;
              if (sequence.level().name == previousName) return 18;
              previousName = sequence.level().name;
              names.insert(sequence.level().name);
              const auto path = sequence.solution();
              if (path.size() != sequence.level().tiles.size()) return 19;
              for (int index : path) if (!sequence.activate(index)) return 20;
              if (!sequence.solved()) return 21;
          }
          if (names.size() != 7) return 17; // Each task occurs once per shuffled cycle.
      }
      out << "OK difficulty " << i + 1 << ": 64 solved variants, " << tasks.size() << " task types in random order" << Qt::endl;
    }
    return 0;
}
