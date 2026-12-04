#pragma once

#include <QString>
#include <QVector>

enum class Rule { Normal, NeighborsFirst, MeFirst, Number, Key, Lock, Exact, Star };

struct Tile {
    Rule rule = Rule::Normal;
    int value = 0;
    bool closed = false;
};

struct Level {
    QString name;
    QString group;
    QString description;
    int columns = 3;
    QVector<Tile> tiles;
};

class PuzzleLogic {
public:
    static const QVector<Level> &levels();
    bool start(int levelIndex);
    bool start(int levelIndex, quint32 seed);
    void restart();
    bool undo();
    QString reason(int index) const;
    bool activate(int index);
    bool solved() const;
    int cleared() const;
    int moves() const { return m_history.size(); }
    int levelIndex() const { return m_levelIndex; }
    const Level &level() const { return m_level; }
    QString hint() const;
    QVector<int> solution() const;
    static QString label(const Tile &tile);
    static QString ruleName(const Tile &tile);
private:
    QVector<int> neighbors(int index) const;
    Level m_level;
    Level m_initial;
    QVector<QVector<int>> m_remainingTasks = QVector<QVector<int>>(3);
    QVector<int> m_lastTask = {-1, -1, -1};
    int m_levelIndex = -1;
    QVector<int> m_history;
};
