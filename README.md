# spirt-game

## Головоломка (новый режим)

В меню три уровня сложности. Внутри каждого четыре типа задач появляются в случайном порядке:

1. **Простой** — поле 3×3, одно правило за раз: «Сначала соседи», «Сначала я», числа по порядку или ключ и замок.
2. **Средний** — поле 4×4, сочетания двух-трёх правил: две жёлтые, ключ и числа, точное число соседей либо жёлтая с ключом.
3. **Сложный** — поле 4×4, связанные ограничения: жёлтые узлы, ключевой порядок, четыре розовые плитки или все правила вместе.

После выбора сложности игра берёт задачу из перемешанной очереди и случайно расставляет её плитки. Каждый тип встречается один раз за цикл из четырёх задач; затем очередь снова перемешивается, без повторения последней задачи сразу после неё. Генератор находит допустимый порядок закрытия, подбирает значения розовых плиток и проверяет решение по настоящим правилам. «Следующая задачка» выбирает следующую задачу той же сложности; «Заново» и команда `restart` возвращают ту же исходную расстановку. Генерация ограничена 256 попытками; если вариант не найден, текущая партия сохраняется и появляется сообщение.

Цель — закрыть все плитки. Соседями считаются все клетки вокруг, включая диагональные: 8 в центре, 5 на краю и 3 в углу. Закрытые плитки оставляют пустой контур, размеры и позиции остальных клеток сохраняются.

- `•` — обычная плитка.
- «Сначала соседи» — закрывается после всех своих соседей, включая угловые.
- «Сначала я» — пока открыта, не даёт закрывать своих соседей, включая угловые.
- `1`, `2`, `3` — закрываются по возрастанию номера.
- «Ключ» открывает плитки «Замок».
- Розовая плитка показывает «Нужно» (условие) и «Рядом» (открытых соседей сейчас). Её можно закрыть, когда значения равны.
- `★` — последняя плитка уровня.

При запрещённом ходе игра объясняет причину и не меняет поле. «Отменить» возвращает предыдущий ход. «Подсказка» ищет ход, после которого задача остаётся проходимой. Команды: `level 1` — простой, `level 2` — средний, `level 3` — сложный; `restart` повторяет задачу. Ошибочный ввод оставляет игру без изменений.

Защита от тупиков: перед каждым ходом проверяется наличие полного решения после него. Даже если локальное правило разрешает клик, ход отклоняется, если он навсегда блокирует другую плитку. Это предотвращает ситуацию «осталась звезда и розовая без нужного соседа».

Таймер начинается с первого нажатия на клетку, включая ошибочный клик. До этого можно читать условия, открывать правила и пользоваться подсказкой без отсчёта времени. После победы время фиксируется; отмена победного хода продолжает отсчёт. «Заново» и новая задача обнуляют таймер и снова ждут первого клика. Наведение подсвечивает соседей; клетки имеют постоянный размер и остаются на месте.

Кнопка «Правила» объясняет все типы плиток. Тест `puzzle_grid_stays_fixed` проверяет геометрию всех клеток после ошибочного хода, закрытия целых рядов и отмены. Тест логики отдельно проверяет блокировку диагональных соседей для обеих жёлтых плиток.

Тест `puzzle_moves_preserve_solution` использует независимую модель правил и перебирает все достижимые безопасные состояния 12 тестовых задач (по одной каждого типа). Для каждого локально разрешённого хода проверяется, что потеря решения блокируется без изменения поля и истории. Интерфейсный тест также проверяет старт таймера только после клика, сброс при повторе, остановку после победы и продолжение после отмены.

Факт решения задачи выбранной сложности сохраняется между запусками в `puzzle-difficulty-progress.json` внутри системного каталога данных приложения. Формат: `{"version":1,"completed":[1,2]}`, номера означают сложности 1–3. Старые файлы прогресса сохраняются отдельно. Отсутствующий файл означает новый профиль; повреждённый файл вызывает сообщение и не перезаписывается автоматически.

Сборка: C++17, Qt 6.5+ Widgets, CMake 3.19+.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/путь/к/Qt/6.x/компилятор
cmake --build build
ctest --test-dir build --output-on-failure
```

Проверочные сценарии: выбрать каждую сложность; пройти задачу; нажать «Сначала соседи» раньше соседей; нажать соседа «Сначала я» до неё; сделать ход и отменить; сравнить «Заново» и «Следующая задачка»; ввести `level 3` и ошибочную команду `level 4`; загрузить повреждённый файл прогресса. Тест `puzzlelogic_test` генерирует по 64 задачи каждой сложности, проигрывает решения, проверяет состав правил, диагонали, повтор задачи и перемешанную очередь без пропусков. `progressstore_test` проверяет запись, чтение и неверный формат.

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
