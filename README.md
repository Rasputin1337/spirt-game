# spirt-game

## Головоломка (новый режим)

В приложении четыре сложных уровня с перемешиваемыми раскладками на поле 4×4:

1. **Жёлтые узлы** — порядок жёлтых плиток и точное число соседей.
2. **Ключевой порядок** — ключ, два замка, числа и точное число соседей.
3. **Точный расчёт** — четыре розовые плитки с общими соседями.
4. **Переплетение** — сочетание всех правил.

При входе на уровень создаётся новая расстановка плиток. Генератор сначала находит допустимый порядок закрытия, подбирает по нему значения розовых плиток и проверяет решение по настоящим правилам. «Новая раскладка» создаёт другой вариант; «Заново» и команда `restart` возвращают ту же исходную расстановку. Генерация ограничена 256 попытками; если вариант не найден, текущая партия сохраняется и появляется сообщение.

Цель — закрыть все плитки. Соседями считаются все клетки вокруг, включая диагональные: 8 в центре, 5 на краю и 3 в углу. Закрытые плитки оставляют пустой контур, размеры и позиции остальных клеток сохраняются.

- `•` — обычная плитка.
- «Сначала соседи» — закрывается после всех своих соседей, включая угловые.
- «Сначала я» — пока открыта, не даёт закрывать своих соседей, включая угловые.
- `1`, `2`, `3` — закрываются по возрастанию номера.
- «Ключ» открывает плитки «Замок».
- Розовая плитка с числом — требует ровно столько открытых соседей.
- `★` — последняя плитка уровня.

При запрещённом ходе игра объясняет причину и не меняет поле. «Отменить» возвращает предыдущий ход. «Подсказка» ищет ход, после которого уровень остаётся проходимым. В поле ввода работают команды `level 1` … `level 4` и `restart`; ошибочный ввод оставляет игру без изменений.

Кнопка «Правила» объясняет все типы плиток. Тест `puzzle_grid_stays_fixed` проверяет геометрию всех клеток после ошибочного хода, закрытия целых рядов и отмены. Тест логики отдельно проверяет блокировку диагональных соседей для обеих жёлтых плиток.

Галочка означает, что решён хотя бы один вариант этого уровня. Результаты сохраняются между запусками в `puzzle-modes-progress.json` внутри системного каталога данных приложения. Формат: `{"version":1,"completed":[1,2]}`. Файл прежних 12 уровней сохраняется отдельно, его результаты не переносятся на новые уровни. Отсутствующий файл означает новый профиль; повреждённый файл вызывает сообщение и не перезаписывается автоматически.

Сборка: C++17, Qt 6.5+ Widgets, CMake 3.19+.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/путь/к/Qt/6.x/компилятор
cmake --build build
ctest --test-dir build --output-on-failure
```

Проверочные сценарии: пройти вариант и перезапустить приложение; нажать «Сначала соседи» раньше соседей; нажать соседа «Сначала я» до неё; сделать ход и отменить; сравнить «Заново» и «Новая раскладка»; ввести `level 4` и ошибочную команду `level 5`; загрузить повреждённый файл прогресса. Тест `puzzlelogic_test` генерирует по 64 варианта каждого уровня, находит и проигрывает решения, проверяет диагонали, повтор партии и смену варианта. `progressstore_test` проверяет запись, чтение и неверный формат.

Новый код головоломки: `puzzlelogic.*` — правила и раскладки, `puzzlewindow.*` — интерфейс, `progressstore.*` — файл прогресса. Старая игровая логика сохранена в репозитории как исторический код. Требование учебного ТЗ о Qt5 остаётся отдельной задачей совместимости: текущая сборка использует Qt6.

Spirt Game - игра, в которой нужно решить головоломку, нажав на цветные кнопки в правильной последовательности.
Участники проекта:
Стариков А.
Пйодь А.
и
Романюк Д.
Ткаченко М.

Отчёт по 1 неделе:
1. Тема выбрана
2. Определены 3 функциональных действия: выбор сложности, нажатие на кнопку и получение обратной связи
3. Задачи распределены понедельно, первая неделя - Романюк Д., вторая - Ткаченко М., третья - Стариков А., последняя - Пьйодь А.
4. Создан и настроен git
5. Создана схема классов (в первом приближении)
## Схема классов проекта

```mermaid
classDiagram
    class MainWindow {
        -GameLogic gameLogic
        -QGridLayout layout
        +startNewGame(int colorCount)
        +onTabClicked()
        +createMenus()
    }
    
    class ColorTab {
        -QColor m_color
        +ColorTab(QColor color)
        +getColor() QColor
    }
    
    class GameLogic {
        -QVector~QColor~ m_sequence
        -int m_currentIndex
        +startLevel(int colorCount)
        +checkClick(QColor color) bool
        +isLevelComplete() bool
    }
    
    class ScoreManager {
        +saveToFile(QString path)
        +loadFromFile(QString path)
    }

    MainWindow *-- ColorTab : создает
    MainWindow --> GameLogic : использует
    MainWindow --> ScoreManager : использует
```
6. Окно запускается и работает



Отчёт по 2 неделе:

1. Задачи распределены понедельно, первая неделя - Романюк Д., вторая - Ткаченко М., третья - Стариков А., последняя - Пьйодь А.
2. Реализовано главное меню, плавная заставка, таймер прохождения
3. Теперь порядок нужных цветов разный
4. Полностью переработан графический дизайн spirt-game
5. Добавлены визуальные подсказки, добавлены фигуры на каждый из цветов для пользователей с нарушением цветового зрения
6. Созданы собственные виджеты HomeWidget и ErrorCountLabel
7. Применен стандартный контейнер std::array
8. Переработан ColorTab
9. Разработана отдельная модель данных GameState, выполнено разделение интерфейса, игровых данных и игровой логики

## Схема классов проекта

```mermaid
classDiagram
    class MainWindow {
        -GameLogic *gameLogic
        -HomeWidget *home
        -ErrorCountLabel *errorCount
        -QGridLayout *board
        +MainWindow(QWidget *parent = nullptr)
        -showHome() void
        -startNewGame(int colorCount) void
        -onTabClicked() void
        -updateRound() void
        -updateStats() void
        -finishRound(bool newRecord) void
    }

    class HomeWidget {
        -std::array~QPushButton *, 3~ levelButtons
        -std::array~QLabel *, 3~ levelRecords
        -int selectedDifficulty
        +HomeWidget(QWidget *parent = nullptr)
        +setRecord(int colorCount, const QString &record) void
        +setSelectedDifficulty(int colorCount) void
        +difficultySelected(int colorCount) void «signal»
    }

    class ColorTab {
        -QColor m_color
        -bool m_target
        +ColorTab(QColor color, QWidget *parent = nullptr)
        +getColor() QColor const
        +setTarget(bool target) void
        +displayColor(QColor color) QColor$
        +symbolFor(QColor color) QString$
        +nameFor(QColor color) QString$
        #paintEvent(QPaintEvent *event) void override
    }

    class ErrorCountLabel {
        -QTimer pulse
        +ErrorCountLabel(QWidget *parent)
        +highlight() void
        +clearHighlight() void
        #paintEvent(QPaintEvent *) void override
    }

    class GameLogic {
        -GameState m_state
        +GameLogic(QObject *parent = nullptr)
        +startLevel(int colorCount, qint64 bestTime) QVector~QColor~
        +abandonRound() void
        +checkClick(QColor color, qint64 elapsedMs) ClickResult
        +getCurrentTargetColor() QColor const
        +state() const GameState & const
    }

    class GameState {
        -int m_difficulty
        -QVector~QColor~ m_sequence
        -int m_position
        -int m_mistakes
        -Status m_status
        -qint64 m_finishTime
        -qint64 m_bestTime
        +isValidDifficulty(int colorCount) bool$
        +difficulty() int const
        +cleared() int const
        +tileCount() int const
        +mistakes() int const
        +status() Status const
        +finishTime() qint64 const
        +bestTime() qint64 const
    }

    class ScoreManager {
        +ScoreManager(QObject *parent = nullptr)
    }

    QMainWindow <|-- MainWindow
    QWidget <|-- HomeWidget
    QPushButton <|-- ColorTab
    QLabel <|-- ErrorCountLabel
    QObject <|-- GameLogic
    QObject <|-- ScoreManager

    MainWindow *-- HomeWidget : владеет через pages
    MainWindow *-- ErrorCountLabel : владеет через game
    MainWindow *-- ColorTab : создает
    MainWindow *-- GameLogic : владеет
    GameLogic *-- GameState : хранит по значению
    MainWindow ..> GameState : использует
    HomeWidget ..> GameState : проверяет сложность
```
