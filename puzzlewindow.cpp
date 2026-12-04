#include "puzzlewindow.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
QString background(const Tile &tile)
{
    switch (tile.rule) {
    case Rule::NeighborsFirst: return "#e8ae43";
    case Rule::MeFirst: return "#f6d467";
    case Rule::Number: return "#739ce1";
    case Rule::Key: return "#59bd98";
    case Rule::Lock: return "#8281ce";
    case Rule::Exact: return "#cf7fba";
    case Rule::Star: return "#dc8c61";
    default: return "#525c72";
    }
}
}

PuzzleWindow::PuzzleWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("Spirt Game · Головоломки");
    resize(940, 800);
    setMinimumSize(820, 780);
    setStyleSheet("QMainWindow, QWidget { background:#151922; color:#f6f7fb; }"
                  "QPushButton { background:#293142; color:#fff; border:2px solid #536078;"
                  " border-radius:12px; padding:9px; font-size:16px; }"
                  "QPushButton:hover { border-color:#eac477; }"
                  "QPushButton:disabled { color:#8590a3; }"
                  "QLabel#heading { font-size:29px; font-weight:700; }"
                  "QLabel#message { color:#f4d18c; font-size:16px; }"
                  "QLineEdit { background:#252c3b; color:white; padding:8px; border:1px solid #657189; }"
                  "QScrollArea { border:none; }");
    pages = new QStackedWidget(this);
    setCentralWidget(pages);
    menuPage = new QWidget(pages);
    gamePage = new QWidget(pages);
    pages->addWidget(menuPage);
    pages->addWidget(gamePage);

    auto *menuLayout = new QVBoxLayout(menuPage);
    menuLayout->setContentsMargins(25, 20, 25, 20);
    auto *menuHeading = new QLabel("Spirt Game · головоломки", menuPage);
    menuHeading->setObjectName("heading");
    menuLayout->addWidget(menuHeading);
    menuLayout->addWidget(new QLabel("Выбери сложность. Задачки внутри идут в случайном порядке.", menuPage));
    auto *scroll = new QScrollArea(menuPage);
    scroll->setWidgetResizable(true);
    auto *listWidget = new QWidget(scroll);
    levelList = new QVBoxLayout(listWidget);
    const auto &levels = PuzzleLogic::levels();
    QString currentGroup;
    for (int i = 0; i < levels.size(); ++i) {
        if (levels[i].group != currentGroup) {
            currentGroup = levels[i].group;
            auto *group = new QLabel(currentGroup, listWidget);
            group->setStyleSheet("font-size:21px; font-weight:700; padding-top:12px;");
            levelList->addWidget(group);
        }
        auto *button = new QPushButton(listWidget);
        button->setMinimumHeight(53);
        button->setAccessibleName("Сложность: " + levels[i].name);
        button->setObjectName(QString("difficulty_%1").arg(i));
        levelList->addWidget(button);
        auto *summary = new QLabel(levels[i].description, listWidget);
        summary->setWordWrap(true);
        levelList->addWidget(summary);
        levelButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i] { startLevel(i); });
    }
    levelList->addStretch();
    scroll->setWidget(listWidget);
    menuLayout->addWidget(scroll);

    auto *gameLayout = new QVBoxLayout(gamePage);
    gameLayout->setContentsMargins(24, 18, 24, 20);
    auto *top = new QHBoxLayout;
    auto *back = new QPushButton("← Сложность", gamePage);
    connect(back, &QPushButton::clicked, this, &PuzzleWindow::showMenu);
    title = new QLabel(gamePage);
    title->setObjectName("heading");
    title->setStyleSheet("font-size:22px; font-weight:700;");
    title->setWordWrap(true);
    title->setFixedHeight(64);
    top->addWidget(back);
    top->addWidget(title, 1);
    auto *restart = new QPushButton("Заново", gamePage);
    connect(restart, &QPushButton::clicked, this, &PuzzleWindow::restartLevel);
    undoButton = new QPushButton("Отменить", gamePage);
    connect(undoButton, &QPushButton::clicked, this, [this] {
        if (logic.undo()) { message->setText("Последний ход отменён"); redraw(); }
    });
    top->addWidget(undoButton);
    top->addWidget(restart);
    gameLayout->addLayout(top);
    description = new QLabel(gamePage);
    description->setWordWrap(true);
    description->setFixedHeight(62);
    description->setStyleSheet("font-size:17px;");
    gameLayout->addWidget(description);
    stats = new QLabel(gamePage);
    gameLayout->addWidget(stats);
    message = new QLabel(gamePage);
    message->setObjectName("message");
    message->setWordWrap(true);
    message->setFixedHeight(68);
    gameLayout->addWidget(message);
    auto *field = new QWidget(gamePage);
    board = new QGridLayout(field);
    board->setSpacing(12);
    board->setAlignment(Qt::AlignCenter);
    gameLayout->addWidget(field, 1);
    auto *newLayout = new QPushButton("Следующая задачка", gamePage);
    connect(newLayout, &QPushButton::clicked, this, [this] { startLevel(logic.levelIndex()); });
    gameLayout->addWidget(newLayout, 0, Qt::AlignRight);
    auto *bottom = new QHBoxLayout;
    auto *rules = new QPushButton("Правила", gamePage);
    connect(rules, &QPushButton::clicked, this, [this] {
        QMessageBox::information(this, "Как играть",
            "Цель — закрыть все плитки. Закрытая клетка остаётся пустой и не сдвигает остальные.\n\n"
            "Соседи — все клетки рядом, в том числе по диагонали. В центре их 8, на краю 5, в углу 3.\n\n"
            "Сначала соседи: закрой все соседние плитки, затем эту жёлтую.\n"
            "Сначала я: жёлтая блокирует соседей, пока ты не закроешь её.\n"
            "По порядку: закрой все меньшие номера перед большим.\n"
            "Ключ: открывает замки уровня.\n"
            "Соседей: N: у розовой плитки должно остаться ровно N открытых соседей.\n"
            "Последняя: звезда закрывается после всех остальных.\n\n"
            "Ошибочный клик не меняет поле. Если зашёл в тупик — отмени ход или начни заново.");
    });
    bottom->addWidget(rules);
    auto *hint = new QPushButton("Подсказка", gamePage);
    connect(hint, &QPushButton::clicked, this, [this] { message->setText(logic.hint()); });
    input = new QLineEdit(gamePage);
    input->setPlaceholderText("Сложность: level 1 / 2 / 3 · restart — повторить");
    connect(input, &QLineEdit::returnPressed, this, &PuzzleWindow::command);
    bottom->addWidget(hint);
    bottom->addWidget(input, 1);
    gameLayout->addLayout(bottom);
    QString loadError;
    progressLoaded = progress.load(&loadError);
    if (!progressLoaded) menuLayout->addWidget(new QLabel(loadError, menuPage));
    refreshProgress();
    showMenu();
}

void PuzzleWindow::refreshProgress()
{
    for (int i = 0; i < levelButtons.size(); ++i)
        levelButtons[i]->setText(PuzzleLogic::levels()[i].name);
}

void PuzzleWindow::showMenu()
{
    refreshProgress();
    pages->setCurrentWidget(menuPage);
}

void PuzzleWindow::startLevel(int index)
{
    if (!logic.start(index)) {
        QMessageBox::information(this, "Раскладка", "Не удалось подобрать раскладку. Попробуй ещё раз.");
        return;
    }
    title->setText(logic.level().group + " · " + logic.level().name);
    description->setText(logic.level().description);
    message->setText("Очисти поле. Соседи считаются по всем 8 направлениям.");
    buildBoard();
    pages->setCurrentWidget(gamePage);
    redraw();
}

void PuzzleWindow::restartLevel()
{
    logic.restart();
    message->setText("Та же раскладка с начала. Соседи считаются по всем 8 направлениям.");
    redraw();
}

void PuzzleWindow::buildBoard()
{
    while (auto *item = board->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const Level &level = logic.level();
    for (int i = 0; i < level.tiles.size(); ++i) {
        auto *button = new QPushButton(board->parentWidget());
        button->setObjectName(QString("tile_%1").arg(i));
        button->setFixedSize(126, 96);
        board->addWidget(button, i / level.columns, i % level.columns);
        connect(button, &QPushButton::clicked, this, [this, i] { clickTile(i); });
    }
}

void PuzzleWindow::redraw()
{
    const Level &level = logic.level();
    for (int i = 0; i < level.tiles.size(); ++i) {
        const Tile &tile = level.tiles[i];
        auto *button = qobject_cast<QPushButton *>(board->itemAtPosition(i / level.columns, i % level.columns)->widget());
        button->setText(tile.closed ? QString() : PuzzleLogic::label(tile));
        button->setEnabled(!tile.closed);
        button->setAccessibleName(QString("Ряд %1, столбец %2: %3")
            .arg(i / level.columns + 1).arg(i % level.columns + 1)
            .arg(PuzzleLogic::ruleName(tile)));
        button->setToolTip(PuzzleLogic::ruleName(tile));
        button->setStyleSheet(tile.closed
            ? "QPushButton { background:#1b2230; border:1px dashed #354055; }"
            : QString("QPushButton { font-size:16px; font-weight:700; color:%1; background:%2; border:2px solid #536078; }"
                      "QPushButton:hover, QPushButton:focus { border:2px solid white; }")
                .arg(tile.rule == Rule::Normal ? "#ffffff" : "#101622", background(tile)));
    }
    stats->setText(QString("Закрыто: %1/%2   ·   Ходы: %3")
        .arg(logic.cleared()).arg(level.tiles.size()).arg(logic.moves()));
    undoButton->setEnabled(logic.moves() > 0);
}

void PuzzleWindow::clickTile(int index)
{
    const QString reason = logic.reason(index);
    if (!reason.isEmpty()) { message->setText(reason); return; }
    logic.activate(index);
    if (logic.solved()) {
        QString error;
        if (progressLoaded && progress.complete(logic.levelIndex() + 1, &error))
            message->setText("Решено! Нажми «Следующая задачка» — сложность сохранится.");
        else message->setText("Задачка решена, но результат не сохранён. " + error);
        refreshProgress();
    } else message->setText("Верный ход. Продолжай или открой подсказку.");
    redraw();
}

void PuzzleWindow::command()
{
    const QStringList words = input->text().trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    input->clear();
    if (words.size() == 1 && words[0].toLower() == "restart") {
        restartLevel();
    } else if (words.size() == 2 && words[0].toLower() == "level") {
        bool ok = false;
        const int number = words[1].toInt(&ok);
        if (ok && number >= 1 && number <= PuzzleLogic::levels().size()) startLevel(number - 1);
        else message->setText("Сложность: level 1 — простой, level 2 — средний, level 3 — сложный.");
    } else message->setText("Команды: level 1 / 2 / 3 или restart.");
}
