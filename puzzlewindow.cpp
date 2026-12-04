#include "puzzlewindow.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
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
    resize(800, 720);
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
    menuLayout->addWidget(new QLabel("Закрой все плитки, соблюдая правила. Выбери уровень:", menuPage));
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
        button->setAccessibleName(QString("Уровень %1: %2").arg(i + 1).arg(levels[i].name));
        levelList->addWidget(button);
        levelButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i] { startLevel(i); });
    }
    levelList->addStretch();
    scroll->setWidget(listWidget);
    menuLayout->addWidget(scroll);

    auto *gameLayout = new QVBoxLayout(gamePage);
    gameLayout->setContentsMargins(24, 18, 24, 20);
    auto *top = new QHBoxLayout;
    auto *back = new QPushButton("← Уровни", gamePage);
    connect(back, &QPushButton::clicked, this, &PuzzleWindow::showMenu);
    title = new QLabel(gamePage);
    title->setObjectName("heading");
    top->addWidget(back);
    top->addWidget(title, 1);
    auto *restart = new QPushButton("Заново", gamePage);
    connect(restart, &QPushButton::clicked, this, [this] { startLevel(logic.levelIndex()); });
    undoButton = new QPushButton("Отменить", gamePage);
    connect(undoButton, &QPushButton::clicked, this, [this] {
        if (logic.undo()) { message->setText("Последний ход отменён"); redraw(); }
    });
    top->addWidget(undoButton);
    top->addWidget(restart);
    gameLayout->addLayout(top);
    description = new QLabel(gamePage);
    description->setWordWrap(true);
    description->setStyleSheet("font-size:17px;");
    gameLayout->addWidget(description);
    stats = new QLabel(gamePage);
    gameLayout->addWidget(stats);
    message = new QLabel(gamePage);
    message->setObjectName("message");
    message->setWordWrap(true);
    gameLayout->addWidget(message);
    auto *field = new QWidget(gamePage);
    board = new QGridLayout(field);
    board->setSpacing(10);
    gameLayout->addWidget(field, 1);
    auto *bottom = new QHBoxLayout;
    auto *hint = new QPushButton("Подсказка", gamePage);
    connect(hint, &QPushButton::clicked, this, [this] { message->setText(logic.hint()); });
    input = new QLineEdit(gamePage);
    input->setPlaceholderText("Команды: level 1…12, restart");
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
        levelButtons[i]->setText(QString("%1  %2. %3  ·  %4")
            .arg(progress.isComplete(i + 1) ? "✓" : "○")
            .arg(i + 1).arg(PuzzleLogic::levels()[i].name)
            .arg(PuzzleLogic::levels()[i].description));
}

void PuzzleWindow::showMenu()
{
    refreshProgress();
    pages->setCurrentWidget(menuPage);
}

void PuzzleWindow::startLevel(int index)
{
    if (!logic.start(index)) return;
    title->setText(QString("%1. %2").arg(index + 1).arg(logic.level().name));
    description->setText(logic.level().description);
    message->setText("Нажми на плитку. Цвет и знак показывают её правило.");
    pages->setCurrentWidget(gamePage);
    redraw();
}

void PuzzleWindow::redraw()
{
    while (auto *item = board->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const Level &level = logic.level();
    for (int i = 0; i < level.tiles.size(); ++i) {
        const Tile &tile = level.tiles[i];
        auto *button = new QPushButton(PuzzleLogic::label(tile), board->parentWidget());
        button->setMinimumSize(76, 76);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        button->setAccessibleName(QString("Ряд %1, столбец %2: %3")
            .arg(i / level.columns + 1).arg(i % level.columns + 1)
            .arg(PuzzleLogic::ruleName(tile)));
        button->setToolTip(PuzzleLogic::ruleName(tile));
        button->setStyleSheet(QString("font-size:30px; font-weight:700; background:%1;").arg(background(tile)));
        button->setVisible(!tile.closed);
        board->addWidget(button, i / level.columns, i % level.columns);
        connect(button, &QPushButton::clicked, this, [this, i] { clickTile(i); });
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
            message->setText("Уровень пройден! Прогресс сохранён.");
        else message->setText("Уровень пройден, но прогресс не сохранён. " + error);
        refreshProgress();
    } else message->setText("Верный ход. Продолжай или открой подсказку.");
    redraw();
}

void PuzzleWindow::command()
{
    const QStringList words = input->text().trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    input->clear();
    if (words.size() == 1 && words[0].toLower() == "restart") {
        startLevel(logic.levelIndex());
    } else if (words.size() == 2 && words[0].toLower() == "level") {
        bool ok = false;
        const int number = words[1].toInt(&ok);
        if (ok && number >= 1 && number <= PuzzleLogic::levels().size()) startLevel(number - 1);
        else message->setText("Укажи номер уровня от 1 до 12: level 3");
    } else message->setText("Команды: level 1…12 или restart. Лишние слова не нужны.");
}
