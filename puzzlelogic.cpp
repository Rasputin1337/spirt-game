#include "puzzlelogic.h"

#include <QStringList>
#include <QSet>

namespace {
Level makeLevel(const QString &name, const QString &group, const QString &description,
                const QStringList &rows)
{
    Level result{name, group, description, int(rows.first().split(' ').size()), {}};
    for (const QString &row : rows) {
        const auto tokens = row.split(' ', Qt::SkipEmptyParts);
        Q_ASSERT(tokens.size() == result.columns);
        for (const QString &token : tokens) {
            Tile tile;
            if (token == "D") tile.rule = Rule::NeighborsFirst;
            else if (token == "U") tile.rule = Rule::MeFirst;
            else if (token == "K") tile.rule = Rule::Key;
            else if (token == "L") tile.rule = Rule::Lock;
            else if (token == "S") tile.rule = Rule::Star;
            else if (token.startsWith('E')) { tile.rule = Rule::Exact; tile.value = token.mid(1).toInt(); }
            else if (token != ".") { tile.rule = Rule::Number; tile.value = token.toInt(); }
            result.tiles.append(tile);
        }
    }
    return result;
}

quint32 stateMask(const PuzzleLogic &logic)
{
    quint32 mask = 0;
    for (int i = 0; i < logic.level().tiles.size(); ++i)
        if (logic.level().tiles[i].closed) mask |= quint32(1) << i;
    return mask;
}

bool canFinish(PuzzleLogic &logic, QSet<quint32> &visited)
{
    if (logic.solved()) return true;
    const quint32 mask = stateMask(logic);
    if (visited.contains(mask)) return false;
    visited.insert(mask);
    for (int i = 0; i < logic.level().tiles.size(); ++i) {
        if (!logic.reason(i).isEmpty()) continue;
        logic.activate(i);
        const bool found = canFinish(logic, visited);
        logic.undo();
        if (found) return true;
    }
    return false;
}
}

const QVector<Level> &PuzzleLogic::levels()
{
    static const QVector<Level> result = {
        makeLevel("Знакомство", "Лёгкие", "Убери обычные плитки. Звезда закрывается последней.",
                  {". . .", ". S .", ". . ."}),
        makeLevel("Освободи жёлтую", "Лёгкие", "↓ закрывается после всех соседей.",
                  {". . .", ". D .", ". . ."}),
        makeLevel("Начни с жёлтой", "Лёгкие", "↑ закрывается раньше соседей.",
                  {". . .", ". U .", ". . ."}),
        makeLevel("По порядку", "Средние", "Числа закрываются по возрастанию.",
                  {". 2 .", "1 . 3", ". . S"}),
        makeLevel("Найди ключ", "Средние", "Ключ открывает замок. Звезда последняя.",
                  {". L .", "K . .", ". . S"}),
        makeLevel("Две жёлтые", "Средние", "↑ освобождает соседей; ↓ ждёт соседей.",
                  {"U . . .", ". . . .", ". . . .", ". . . D"}),
        makeLevel("Оставь двоих", "Сложные", "Кнопка ② требует ровно двух открытых соседей.",
                  {". . . .", ". E2 . .", ". . . .", ". . . S"}),
        makeLevel("Ключ под условием", "Сложные", "Сначала ↑, затем ключ и замок.",
                  {"U K . .", ". . . .", ". . L .", ". . . S"}),
        makeLevel("Цепочка условий", "Сложные", "Сочетай порядок, соседей и точное число.",
                  {"1 . . .", ". D . 2", ". . E1 .", ". . . S"}),
        makeLevel("Общий сосед", "Экспертные", "Обе ② зависят от соседних клеток.",
                  {". . . .", ". E2 . .", ". . E2 .", ". . . S"}),
        makeLevel("Два замка", "Экспертные", "Закрой ключ раньше обоих замков.",
                  {"U . L .", ". . . .", ". K . .", ". . L D"}),
        makeLevel("Финальный узел", "Экспертные", "Все правила вместе: продумай порядок.",
                  {"U . 1 .", ". K . E2", "2 . L .", ". D . S"})
    };
    return result;
}

bool PuzzleLogic::start(int levelIndex)
{
    if (levelIndex < 0 || levelIndex >= levels().size()) return false;
    m_levelIndex = levelIndex;
    m_level = levels()[levelIndex];
    m_history.clear();
    return true;
}

QVector<int> PuzzleLogic::neighbors(int index) const
{
    QVector<int> result;
    const int c = m_level.columns, n = m_level.tiles.size();
    if (index % c) result.append(index - 1);
    if (index % c < c - 1) result.append(index + 1);
    if (index >= c) result.append(index - c);
    if (index + c < n) result.append(index + c);
    return result;
}

QString PuzzleLogic::reason(int index) const
{
    if (index < 0 || index >= m_level.tiles.size()) return "Нет такой клетки";
    const Tile &tile = m_level.tiles[index];
    if (tile.closed) return "Эта плитка уже закрыта";
    if (solved()) return "Уровень уже пройден";
    for (int neighbor : neighbors(index))
        if (!m_level.tiles[neighbor].closed && m_level.tiles[neighbor].rule == Rule::MeFirst)
            return "Сначала закрой соседнюю жёлтую ↑";
    if (tile.rule == Rule::NeighborsFirst) {
        for (int neighbor : neighbors(index))
            if (!m_level.tiles[neighbor].closed) return "Сначала закрой всех соседей ↓";
    }
    if (tile.rule == Rule::Number) {
        for (const Tile &other : m_level.tiles)
            if (other.rule == Rule::Number && !other.closed && other.value < tile.value)
                return "Сначала закрой меньший номер";
    }
    if (tile.rule == Rule::Lock) {
        for (const Tile &other : m_level.tiles)
            if (other.rule == Rule::Key && !other.closed) return "Сначала найди ключ";
    }
    if (tile.rule == Rule::Exact) {
        int open = 0;
        for (int neighbor : neighbors(index)) open += !m_level.tiles[neighbor].closed;
        if (open != tile.value)
            return QString("Нужно ровно %1 открытых соседей; сейчас %2").arg(tile.value).arg(open);
    }
    if (tile.rule == Rule::Star && cleared() != m_level.tiles.size() - 1)
        return "Звезда закрывается последней";
    return {};
}

bool PuzzleLogic::activate(int index)
{
    if (!reason(index).isEmpty()) return false;
    m_level.tiles[index].closed = true;
    m_history.append(index);
    return true;
}

bool PuzzleLogic::undo()
{
    if (m_history.isEmpty()) return false;
    m_level.tiles[m_history.takeLast()].closed = false;
    return true;
}

int PuzzleLogic::cleared() const
{
    int result = 0;
    for (const Tile &tile : m_level.tiles) result += tile.closed;
    return result;
}

bool PuzzleLogic::solved() const
{
    return !m_level.tiles.isEmpty() && cleared() == m_level.tiles.size();
}

QString PuzzleLogic::hint() const
{
    PuzzleLogic copy = *this;
    for (int i = 0; i < m_level.tiles.size(); ++i) {
        if (!reason(i).isEmpty()) continue;
        copy.activate(i);
        QSet<quint32> visited;
        const bool safe = canFinish(copy, visited);
        copy.undo();
        if (safe) return QString("Подходящий ход: ряд %1, столбец %2")
            .arg(i / m_level.columns + 1).arg(i % m_level.columns + 1);
    }
    return "Из текущего положения решения нет. Используй «Отменить» или «Заново».";
}

QString PuzzleLogic::label(const Tile &tile)
{
    switch (tile.rule) {
    case Rule::NeighborsFirst: return "↓";
    case Rule::MeFirst: return "↑";
    case Rule::Number: return QString::number(tile.value);
    case Rule::Key: return "⚷";
    case Rule::Lock: return "▣";
    case Rule::Exact: return QString("%1").arg(tile.value);
    case Rule::Star: return "★";
    default: return "•";
    }
}

QString PuzzleLogic::ruleName(const Tile &tile)
{
    switch (tile.rule) {
    case Rule::NeighborsFirst: return "Сначала соседи";
    case Rule::MeFirst: return "Сначала я";
    case Rule::Number: return QString("Порядок %1").arg(tile.value);
    case Rule::Key: return "Ключ";
    case Rule::Lock: return "Замок";
    case Rule::Exact: return QString("Ровно %1 соседа").arg(tile.value);
    case Rule::Star: return "Последняя звезда";
    default: return "Обычная плитка";
    }
}
