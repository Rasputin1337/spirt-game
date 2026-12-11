#include "puzzlelogic.h"

#include <QStringList>
#include <QSet>
#include <QRandomGenerator>
#include <algorithm>
#include <random>
#include <numeric>
#include <bitset>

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
            else if (token == "W") tile.rule = Rule::DoubleTap;
            else if (token.startsWith('E')) { tile.rule = Rule::Exact; tile.value = token.mid(1).toInt(); }
            else if (token != ".") { tile.rule = Rule::Number; tile.value = token.toInt(); }
            result.tiles.append(tile);
        }
    }
    return result;
}

}

namespace {
const QVector<Level> &taskPool(int difficulty)
{
    static const QVector<QVector<Level>> pools = {
      {
        makeLevel("Сначала соседи", "Простой", "Убери все плитки вокруг жёлтой, затем её.",
                  {". . .", ". D .", ". . ."}),
        makeLevel("Сначала я", "Простой", "Закрой жёлтую раньше соседей.",
                  {". . .", ". U .", ". . ."}),
        makeLevel("По порядку", "Простой", "Закрой числа по порядку: 1, 2, 3.",
                  {"1 . .", ". 2 .", ". . 3"}),
        makeLevel("Ключ и замок", "Простой", "Сначала ключ, затем замок. Остальные — в любом порядке.",
                  {"K . .", ". L .", ". . ."}),
        makeLevel("Последняя звезда", "Простой", "Убери обычные плитки, затем звезду.",
                  {". . .", ". S .", ". . ."}),
        makeLevel("Длинная цепочка", "Простой", "Закрой числа по порядку от 1 до 5.",
                  {"1 . 2", ". 3 .", "4 . 5"}),
        makeLevel("Один ключ — два замка", "Простой", "Закрой ключ. Он откроет оба замка.",
                  {"K . L", ". . .", "L . ."})
      },
      {
        makeLevel("Две жёлтые", "Средний", "«Сначала я» раньше соседей, «Сначала соседи» — после них. Плитка «Двойной клик» закрывается двумя нажатиями.",
                  {"U . . .", ". . W .", ". . . .", ". . D S"}),
        makeLevel("Ключ и числа", "Средний", "Ключ перед замком. Числа по порядку. Звезда последняя.",
                  {"K . 1 .", ". L . .", "2 . . .", ". . . S"}),
        makeLevel("Оставь соседей", "Средний", "Оставь розовой ровно указанное число соседей.",
                  {". . . .", ". E2 . .", ". . . .", ". . . S"}),
        makeLevel("Жёлтая и ключ", "Средний", "Жёлтая открывает соседей. Ключ открывает замок. Двойной клик закрывает «строптивую» плитку.",
                  {"U K . .", ". . . .", ". . L .", "W . . S"}),
        makeLevel("Числа вокруг жёлтой", "Средний", "Соблюдай порядок чисел и освободи жёлтую от соседей.",
                  {"1 . . .", ". D . 2", ". . . .", "3 . . S"}),
        makeLevel("Жёлтая и два замка", "Средний", "Открой соседей жёлтой, найди ключ и убери оба замка.",
                  {"U . K .", ". . . L", "L . . .", ". . . S"}),
        makeLevel("Сосед и ключ", "Средний", "Ключ открывает замок. Розовой оставь нужное число соседей.",
                  {"K . . .", ". E1 . .", ". . L .", ". . . S"})
      },
      {
        makeLevel("Жёлтые узлы", "Сложный", "Жёлтые задают порядок. Розовым оставь нужное число соседей.",
                  {"U . . E2", ". D . .", "E1 . . .", ". . . S"}),
        makeLevel("Ключевой порядок", "Сложный", "Ключ, два замка и числа. Сохрани соседей розовых плиток.",
                  {"K L E2 .", "1 . . 2", ". E1 . L", ". . 3 S"}),
        makeLevel("Точный расчёт", "Сложный", "Четыре розовые плитки делят соседей. Планируй, кого оставить.",
                  {". E1 . .", "E2 . E2 .", ". E1 . .", ". . . S"}),
        makeLevel("Переплетение", "Сложный", "Все условия вместе. Ключ, порядок, жёлтые, двойной клик и точное число соседей.",
                  {"U . 1 E2", ". K . L", "2 W E1 .", ". D . S"}),
        makeLevel("Числовой узел", "Сложный", "Соедини порядок чисел, ключ с замком и условия двух розовых плиток.",
                  {"1 K . E1", ". 2 L .", "E2 . 3 .", ". . . S"}),
        makeLevel("Замки и соседи", "Сложный", "Жёлтая, два замка, двойной клик и три розовые плитки делят поле.",
                  {"U K . E1", "L . E2 .", "W E3 . L", ". . . S"}),
        makeLevel("Соседи по цепочке", "Сложный", "Закрой четыре числа по порядку, сохраняя соседей трёх розовых плиток.",
                  {"1 . E1 .", ". 2 . E2", "E1 . 3 .", ". . 4 S"})
      }
    };
    return pools[difficulty];
}
}

const QVector<Level> &PuzzleLogic::levels()
{
    static const QVector<Level> result = {
        {"Простой", "", "7 разновидностей · 9 плиток · одно правило за раз", 3, {}},
        {"Средний", "", "7 разновидностей · 16 плиток · сочетания правил", 4, {}},
        {"Сложный", "", "7 разновидностей · 16 плиток · связанные ограничения", 4, {}}
    };
    return result;
}

bool PuzzleLogic::start(int levelIndex)
{
    return start(levelIndex, QRandomGenerator::global()->generate());
}

bool PuzzleLogic::start(int levelIndex, quint32 seed)
{
    if (levelIndex < 0 || levelIndex >= levels().size()) return false;
    std::mt19937 generator(seed);
    auto remaining = m_remainingTasks[levelIndex];
    if (remaining.isEmpty()) {
        remaining.resize(taskPool(levelIndex).size());
        std::iota(remaining.begin(), remaining.end(), 0);
        std::shuffle(remaining.begin(), remaining.end(), generator);
        if (remaining.last() == m_lastTask[levelIndex])
            std::swap(remaining.first(), remaining.last());
    }
    const int taskIndex = remaining.last();
    // Generate a legal complete ordering first, then derive the exact-neighbor
    // counts from that ordering. Replaying it verifies the real rules as well.
    for (int attempt = 0; attempt < 256; ++attempt) {
        PuzzleLogic candidate;
        candidate.m_level = taskPool(levelIndex)[taskIndex];
        std::shuffle(candidate.m_level.tiles.begin(), candidate.m_level.tiles.end(), generator);
        Level generated = candidate.m_level;
        for (Tile &tile : candidate.m_level.tiles)
            if (tile.rule == Rule::Exact) tile.rule = Rule::Normal;
        QVector<int> order;
        bool valid = true;
        while (!candidate.solved()) {
            QVector<int> available;
            for (int i = 0; i < generated.tiles.size(); ++i)
                if (candidate.reason(i).isEmpty()) available.append(i);
            if (available.isEmpty()) { valid = false; break; }
            const int index = available[std::uniform_int_distribution<int>(0, int(available.size()) - 1)(generator)];
            if (generated.tiles[index].rule == Rule::Exact) {
                int count = 0;
                const auto adjacent = candidate.neighbors(index);
                for (int neighbor : adjacent) count += !candidate.m_level.tiles[neighbor].closed;
                // Exact tiles must require preparation, rather than being free
                // at the beginning or acting as another 'neighbors first'.
                if (count < 1 || count > 3 || count == adjacent.size()) { valid = false; break; }
                generated.tiles[index].value = count;
            }
            candidate.m_level.tiles[index].closed = true;
            order.append(index);
        }
        if (!valid) continue;
        candidate.m_level = generated;
        candidate.m_history.clear();
        for (int index : order) {
            if (!candidate.reason(index).isEmpty()) { valid = false; break; }
            candidate.m_level.tiles[index].closed = true;
        }
        if (!valid || !candidate.solved()) continue;
        bool same = m_levelIndex == levelIndex && m_initial.tiles.size() == generated.tiles.size();
        for (int i = 0; same && i < generated.tiles.size(); ++i)
            same = generated.tiles[i].rule == m_initial.tiles[i].rule
                && generated.tiles[i].value == m_initial.tiles[i].value;
        if (same) continue;
        m_levelIndex = levelIndex;
        remaining.removeLast();
        m_remainingTasks[levelIndex] = remaining;
        m_lastTask[levelIndex] = taskIndex;
        m_initial = generated;
        restart();
        prepareSolver();
        return true;
    }
    return false; // Keep the existing game intact if generation fails.
}

void PuzzleLogic::restart()
{
    m_level = m_initial;
    m_history.clear();
}

QVector<int> PuzzleLogic::neighbors(int index) const
{
    QVector<int> result;
    const int c = m_level.columns, n = m_level.tiles.size();
    const int row = index / c, column = index % c;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            const int r = row + dr, col = column + dc;
            if (r >= 0 && col >= 0 && col < c && r * c + col < n)
                result.append(r * c + col);
        }
    }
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
            return "Эту клетку блокирует жёлтая «Сначала я». Закрой жёлтую первой — диагонали тоже считаются.";
    if (tile.rule == Rule::NeighborsFirst) {
        int remaining = 0;
        for (int neighbor : neighbors(index)) remaining += !m_level.tiles[neighbor].closed;
        if (remaining) return QString("Сначала закрой плитки вокруг этой жёлтой, включая угловые. Осталось: %1.").arg(remaining);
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
            return QString("Розовая плитка: рядом нужно %1, сейчас %2. Диагонали тоже считаются.").arg(tile.value).arg(open);
    }
    if (tile.rule == Rule::Star && cleared() != m_level.tiles.size() - 1)
        return "Звезда закрывается последней";
    return {};
}

bool PuzzleLogic::activate(int index)
{
    if (!moveError(index).isEmpty()) return false;
    m_level.tiles[index].closed = true;
    m_level.tiles[index].primed = false;
    m_history.append(index);
    return true;
}

bool PuzzleLogic::prime(int index)
{
    if (index < 0 || index >= m_level.tiles.size()) return false;
    if (m_level.tiles[index].closed || m_level.tiles[index].primed) return false;
    if (m_level.tiles[index].rule != Rule::DoubleTap) return false;
    if (!moveError(index).isEmpty()) return false;
    m_level.tiles[index].primed = true;
    return true;
}

bool PuzzleLogic::undo()
{
    if (m_history.isEmpty()) return false;
    const int index = m_history.takeLast();
    m_level.tiles[index].closed = false;
    if (m_level.tiles[index].rule == Rule::DoubleTap)
        m_level.tiles[index].primed = true;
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
    const auto path = solution();
    if (!path.isEmpty()) return QString("Подходящий ход: ряд %1, столбец %2")
        .arg(path.first() / m_level.columns + 1).arg(path.first() % m_level.columns + 1);
    if (solved()) return "Поле очищено! Попробуй новую раскладку.";
    return "Из текущего положения решения нет. Используй «Отменить» или «Заново».";
}

QVector<int> PuzzleLogic::solution() const
{
    QVector<int> path;
    quint32 mask = closedMask();
    if (m_level.tiles.isEmpty() || !canSolve(mask)) return {};
    while (mask != m_fullMask) {
        const int index = m_solutionCache.value(mask, -1);
        if (index < 0) return {};
        path.append(index);
        mask |= quint32(1) << index;
    }
    return path;
}

int PuzzleLogic::openNeighbors(int index) const
{
    if (index < 0 || index >= m_level.tiles.size()) return 0;
    int count = 0;
    for (int neighbor : neighbors(index)) count += !m_level.tiles[neighbor].closed;
    return count;
}

void PuzzleLogic::prepareSolver()
{
    m_solutionCache.clear();
    const int size = m_level.tiles.size();
    m_fullMask = (quint32(1) << size) - 1;
    m_firstMask = m_keyMask = 0;
    m_neighborMasks.fill(0, size);
    m_beforeMasks.fill(0, size);
    for (int i = 0; i < size; ++i) {
        for (int neighbor : neighbors(i)) m_neighborMasks[i] |= quint32(1) << neighbor;
        if (m_level.tiles[i].rule == Rule::MeFirst) m_firstMask |= quint32(1) << i;
        if (m_level.tiles[i].rule == Rule::Key) m_keyMask |= quint32(1) << i;
        for (int j = 0; j < size; ++j)
            if (m_level.tiles[j].rule == Rule::Number && m_level.tiles[j].value < m_level.tiles[i].value)
                m_beforeMasks[i] |= quint32(1) << j;
    }
}

quint32 PuzzleLogic::closedMask() const
{
    quint32 mask = 0;
    for (int i = 0; i < m_level.tiles.size(); ++i)
        if (m_level.tiles[i].closed) mask |= quint32(1) << i;
    return mask;
}

bool PuzzleLogic::localAllowed(int index, quint32 mask) const
{
    if (mask & (quint32(1) << index)) return false;
    const quint32 open = m_fullMask & ~mask;
    const quint32 adjacent = m_neighborMasks[index] & open;
    if (adjacent & m_firstMask) return false;
    const Tile &tile = m_level.tiles[index];
    switch (tile.rule) {
    case Rule::NeighborsFirst: return adjacent == 0;
    case Rule::Number: return (m_beforeMasks[index] & open) == 0;
    case Rule::Lock: return (m_keyMask & open) == 0;
    case Rule::Exact: return int(std::bitset<32>(adjacent).count()) == tile.value;
    case Rule::Star: return (open & (open - 1)) == 0;
    default: return true;
    }
}

bool PuzzleLogic::canSolve(quint32 mask) const
{
    if (mask == m_fullMask) return true;
    const auto cached = m_solutionCache.constFind(mask);
    if (cached != m_solutionCache.constEnd()) return cached.value() >= 0;
    for (int i = 0; i < m_level.tiles.size(); ++i) {
        if (localAllowed(i, mask) && canSolve(mask | (quint32(1) << i))) {
            m_solutionCache.insert(mask, i);
            return true;
        }
    }
    m_solutionCache.insert(mask, -1);
    return false;
}

QString PuzzleLogic::moveError(int index) const
{
    const QString error = reason(index);
    if (!error.isEmpty()) return error;
    if (!canSolve(closedMask() | (quint32(1) << index)))
        return "Этот ход приведёт к тупику. Сначала закрой другую плитку — поле не изменено.";
    return {};
}

QString PuzzleLogic::label(const Tile &tile)
{
    switch (tile.rule) {
    case Rule::NeighborsFirst: return "Сначала\nсоседи";
    case Rule::MeFirst: return "Сначала\nя";
    case Rule::Number: return QString("По порядку\n%1").arg(tile.value);
    case Rule::Key: return "Ключ";
    case Rule::Lock: return "Замок";
    case Rule::Exact: return QString("Соседей: %1").arg(tile.value);
    case Rule::Star: return "★\nПоследняя";
    case Rule::DoubleTap: return "Двойной\nклик";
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
    case Rule::Exact: return QString("Нужно открытых соседей: %1").arg(tile.value);
    case Rule::Star: return "Последняя звезда";
    case Rule::DoubleTap: return "Двойной клик";
    default: return "Обычная плитка";
    }
}
