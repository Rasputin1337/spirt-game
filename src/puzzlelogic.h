#pragma once

#include <QString>
#include <QVector>
#include <QHash>

enum class Rule { Normal, NeighborsFirst, MeFirst, Number, Key, Lock, Exact, Star, DoubleTap };

struct Tile {
    Rule rule = Rule::Normal;
    int value = 0;
    bool closed = false;
    bool primed = false;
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
    QString moveError(int index) const;
    int openNeighbors(int index) const;
    QVector<int> adjacentTiles(int index) const { return neighbors(index); }
    bool activate(int index);
    bool prime(int index);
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
    quint32 closedMask() const;
    bool localAllowed(int index, quint32 mask) const;
    bool canSolve(quint32 mask) const;
    void prepareSolver();
    QVector<quint32> m_neighborMasks;
    QVector<quint32> m_beforeMasks;
    quint32 m_firstMask = 0;
    quint32 m_keyMask = 0;
    quint32 m_fullMask = 0;
    mutable QHash<quint32, int> m_solutionCache;
    Level m_level;
    Level m_initial;
    QVector<QVector<int>> m_remainingTasks = QVector<QVector<int>>(3);
    QVector<int> m_lastTask = {-1, -1, -1};
    int m_levelIndex = -1;
    QVector<int> m_history;
};
