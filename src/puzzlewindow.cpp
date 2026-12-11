#include "puzzlewindow.h"
#include "profiledialog.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QTimer>
#include <QEvent>
#include <QSet>
#include <QResizeEvent>
#include <algorithm>

namespace {
constexpr qint64 kHardLevelPenaltyMs = 5000;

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
    case Rule::DoubleTap: return "#4fb8c9";
    default: return "#525c72";
    }
}
}

PuzzleWindow::PuzzleWindow(QWidget *parent, const QString &progressFile)
    : QMainWindow(parent), progress(progressFile)
{
    setWindowTitle("Spirt Game · Головоломки");
    resize(940, 740);
    setMinimumSize(820, 700);
    setStyleSheet("QMainWindow, QWidget { background:#151922; color:#f6f7fb; }"
                  "QPushButton { background:#293142; color:#fff; border:2px solid #536078;"
                  " border-radius:12px; padding:9px; font-size:16px; }"
                  "QPushButton:hover { border-color:#eac477; }"
                  "QPushButton:disabled { color:#8590a3; }"
                  "QPushButton[difficultySwitch=\"true\"]:checked { background:#435777; border-color:#a9c5f2; }"
                  "QLabel#heading { font-size:29px; font-weight:700; }"
                  "QLabel#message { color:#f4d18c; font-size:16px; }"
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
    auto *menuHeader = new QHBoxLayout;
    menuHeader->addWidget(menuHeading, 1);
    auto *menuProfile = new QPushButton("Профиль", menuPage);
    menuProfile->setObjectName("menuProfileButton");
    connect(menuProfile, &QPushButton::clicked, this, &PuzzleWindow::showProfile);
    menuHeader->addWidget(menuProfile);
    menuLayout->addLayout(menuHeader);
    playerSummary = new QLabel(menuPage);
    playerSummary->setObjectName("playerSummary");
    playerSummary->setWordWrap(true);
    menuLayout->addWidget(playerSummary);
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
    gameLayout->setContentsMargins(16, 12, 16, 12);
    gameLayout->setSpacing(6);
    auto *top = new QHBoxLayout;
    auto *back = new QPushButton("← Сложность", gamePage);
    connect(back, &QPushButton::clicked, this, &PuzzleWindow::showMenu);
    title = new QLabel(gamePage);
    title->setObjectName("heading");
    title->setStyleSheet("font-size:18px; font-weight:700;");
    title->setWordWrap(true);
    title->setFixedHeight(44);
    top->addWidget(back);
    top->addWidget(title, 1);
    auto *restart = new QPushButton("Заново", gamePage);
    restart->setObjectName("restartButton");
    connect(restart, &QPushButton::clicked, this, &PuzzleWindow::restartLevel);
    undoButton = new QPushButton("Отменить", gamePage);
    connect(undoButton, &QPushButton::clicked, this, [this] {
        if (logic.undo()) { resumeClock(); message->setText("Последний ход отменён"); redraw(); }
    });
    top->addWidget(undoButton);
    top->addWidget(restart);
    gameLayout->addLayout(top);
    description = new QLabel(gamePage);
    description->setObjectName("conditions");
    description->setWordWrap(true);
    description->setFixedHeight(64);
    description->setStyleSheet("font-size:14px; color:#d5dce9;");
    gameLayout->addWidget(description);
    stats = new QLabel(gamePage);
    stats->setObjectName("stats");
    stats->setFixedHeight(26);
    auto *statsRow = new QHBoxLayout;
    statsRow->addWidget(stats, 1);
    timeLabel = new QLabel(gamePage);
    timeLabel->setObjectName("elapsedTime");
    timeLabel->setFixedSize(160, 26);
    timeLabel->setStyleSheet("font-size:16px; font-weight:700;");
    statsRow->addWidget(timeLabel);
    gameLayout->addLayout(statsRow);
    timer = new QTimer(this);
    timer->setObjectName("roundTimer");
    timer->setInterval(100);
    timer->setTimerType(Qt::PreciseTimer);
    connect(timer, &QTimer::timeout, this, &PuzzleWindow::updateClock);
    updateClock();
    message = new QLabel(gamePage);
    message->setObjectName("message");
    message->setTextFormat(Qt::RichText);
    message->setWordWrap(true);
    message->setFixedHeight(48);
    message->setStyleSheet("font-size:14px; color:#f4d18c;");
    gameLayout->addWidget(message);
    auto *field = new QWidget(gamePage);
    field->setMinimumSize(0, 0);
    field->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    board = new QGridLayout(field);
    board->setSizeConstraint(QLayout::SetNoConstraint);
    board->setSpacing(8);
    board->setContentsMargins(0, 0, 0, 0);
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
            "Розовая: «Нужно» — требуемое число открытых соседей, «Рядом» — сколько их сейчас.\n"
            "Двойной клик: закрывается вторым нажатием; после первого она взведена и подсвечена.\n"
            "Последняя: звезда закрывается после всех остальных.\n\n"
            "Игра не разрешит ход, после которого решения не останется. Поле при отказе не меняется.\n"
            "На сложном уровне запрещённый ход добавляет 5 секунд штрафа к времени.\n"
            "Наведи курсор на плитку: её соседи будут выделены. Время останавливается после победы.");
    });
    bottom->addWidget(rules);
    auto *hint = new QPushButton("Подсказка", gamePage);
    connect(hint, &QPushButton::clicked, this, [this] { message->setText(logic.hint()); });
    bottom->addWidget(hint);
    auto *profile = new QPushButton("Профиль", gamePage);
    profile->setObjectName("profileButton");
    connect(profile, &QPushButton::clicked, this, &PuzzleWindow::showProfile);
    bottom->addWidget(profile);
    bottom->addStretch();
    bottom->addWidget(new QLabel("Сложность:", gamePage));
    for (int i = 0; i < levels.size(); ++i) {
        auto *button = new QPushButton(levels[i].name, gamePage);
        button->setObjectName(QString("switchDifficulty_%1").arg(i));
        button->setAccessibleName("Выбрать сложность: " + levels[i].name);
        button->setProperty("difficultySwitch", true);
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setMinimumHeight(40);
        difficultyButtons.append(button);
        connect(button, &QPushButton::clicked, this, [this, i] {
            if (logic.levelIndex() != i) startLevel(i);
        });
        bottom->addWidget(button);
    }
    gameLayout->addLayout(bottom);
    QString loadError;
    progress.load(&loadError);
    storageWarning = new QLabel(loadError, menuPage);
    storageWarning->setWordWrap(true);
    storageWarning->setStyleSheet("color:#f4d18c;");
    menuLayout->addWidget(storageWarning);
    refreshProgress();
    showMenu();
}

void PuzzleWindow::refreshProgress()
{
    int completed = 0;
    for (int i = 1; i <= 3; ++i) completed += progress.isComplete(i);
    QStringList bestTimes;
    const QVector<Level> &allLevels = PuzzleLogic::levels();
    for (int i = 1; i <= 3; ++i) {
        const QString groupName = allLevels.value((i - 1) * 7).group;
        bestTimes << groupName + ": " + ProfileDialog::bestTimeLine(progress, i);
    }
    playerSummary->setText(QString("Игрок: %1 · Решены задачи на %2 из 3 сложностей\nЛучшие времена — %3")
        .arg(progress.playerName()).arg(completed).arg(bestTimes.join("  ·  ")));
    if (progress.isWritable()) storageWarning->clear();
    for (int i = 0; i < levelButtons.size(); ++i)
        levelButtons[i]->setText(PuzzleLogic::levels()[i].name
            + (progress.isComplete(i + 1) ? "  ✓" : QString()));
}

void PuzzleWindow::showProfile()
{
    const bool wasRunning = timer->isActive();
    pauseClock();
    auto *dialog = new ProfileDialog(progress, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &ProfileDialog::profileChanged, this, &PuzzleWindow::refreshProgress);
    connect(dialog, &QDialog::finished, this, [this, wasRunning] {
        refreshProgress();
        if (wasRunning && pages->currentWidget() == gamePage) resumeClock();
    });
    dialog->open();
}

void PuzzleWindow::showMenu()
{
    pauseClock();
    refreshProgress();
    pages->setCurrentWidget(menuPage);
}

void PuzzleWindow::startLevel(int index)
{
    changingBoard = true;
    if (!logic.start(index)) {
        changingBoard = false;
        QMessageBox::information(this, "Раскладка", "Не удалось подобрать раскладку. Попробуй ещё раз.");
        return;
    }
    title->setText(logic.level().group + " · " + logic.level().name);
    for (int i = 0; i < difficultyButtons.size(); ++i)
        difficultyButtons[i]->setChecked(i == index);
    QStringList rules;
    QSet<Rule> seen;
    for (const Tile &tile : logic.level().tiles) seen.insert(tile.rule);
    for (Rule rule : {Rule::MeFirst, Rule::NeighborsFirst, Rule::Number, Rule::Key, Rule::Exact, Rule::Star, Rule::DoubleTap}) {
        if (!seen.contains(rule)) continue;
        switch (rule) {
        case Rule::NeighborsFirst: rules << "«Сначала соседи»: убери всех вокруг"; break;
        case Rule::MeFirst: rules << "«Сначала я»: закрой раньше соседей"; break;
        case Rule::Number: rules << "Числа: по возрастанию"; break;
        case Rule::Key: rules << "Ключ: открывает замки"; break;
        case Rule::Exact: rules << "Розовая: «Рядом» должно равняться «Нужно»"; break;
        case Rule::Star: rules << "Звезда: последняя"; break;
        case Rule::DoubleTap: rules << "Двойной клик: жми дважды"; break;
        default: break;
        }
    }
    description->setText(rules.join("  ·  "));
    const QVector<ProfileRecord> bestRecords = progress.records(index + 1);
    if (logic.level().group == "Сложный") {
        message->setText(QString::fromUtf8("Прочитай условия. Таймер начнётся с первого нажатия на клетку."
                                           " На сложном уровне за запрещённый ход — <b style=\"color:#eac477;\">+5 секунд</b> штрафа."));
    } else if (bestRecords.isEmpty()) {
        message->setText("Прочитай условия. Таймер начнётся с первого нажатия на клетку. Соседи — включая диагонали.");
    } else {
        message->setText(QString("Прочитай условия. Таймер начнётся с первого нажатия на клетку.%1")
            .arg(QString::fromUtf8(" Твоё лучшее время здесь: <b style=\"color:#eac477;\">%1</b> — попробуй его побить!")
                .arg(ProfileDialog::formatTime(bestRecords.front().ms))));
    }
    highlightedTile = -1;
    buildBoard();
    pages->setCurrentWidget(gamePage);
    gamePage->layout()->activate();
    resizeBoard();
    QTimer::singleShot(0, this, &PuzzleWindow::resizeBoard);
    resetClock();
    redraw();
}

void PuzzleWindow::restartLevel()
{
    logic.restart();
    resetClock();
    message->setText("Та же задача с начала. Таймер ждёт первого нажатия на клетку.");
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
        button->setFixedSize(150, 88);
        button->setProperty("tileIndex", i);
        button->installEventFilter(this);
        board->addWidget(button, i / level.columns, i % level.columns);
        connect(button, &QPushButton::clicked, this, [this, i] { clickTile(i); });
    }
    changingBoard = false;
}

void PuzzleWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    QTimer::singleShot(0, this, &PuzzleWindow::resizeBoard);
}

void PuzzleWindow::resizeBoard()
{
    if (changingBoard || logic.levelIndex() < 0 || pages->currentWidget() != gamePage) return;
    const int columns = logic.level().columns;
    const int rows = logic.level().tiles.size() / columns;
    const QSize available = board->parentWidget()->size();
    const int width = std::min(columns == 3 ? 220 : 180, (available.width() - board->spacing() * (columns - 1)) / columns);
    const int height = std::min(columns == 3 ? 144 : 116, (available.height() - board->spacing() * (rows - 1)) / rows);
    if (width <= 0 || height <= 0) return;
    const QSize size(width, height);
    tileFontSize = std::clamp(height / 5, 16, 22);
    for (int i = 0; i < board->count(); ++i) {
        auto *widget = board->itemAt(i)->widget();
        if (widget->size() != size) widget->setFixedSize(size);
    }
    board->activate();
    redraw();
}

void PuzzleWindow::redraw()
{
    const Level &level = logic.level();
    for (int i = 0; i < level.tiles.size(); ++i) {
        const Tile &tile = level.tiles[i];
        auto *button = qobject_cast<QPushButton *>(board->itemAtPosition(i / level.columns, i % level.columns)->widget());
        button->setText(tile.closed ? QString() : tile.primed
            ? QString::fromUtf8("Ещё\nраз!") : tile.rule == Rule::Exact
            ? QString("Нужно: %1\nРядом: %2").arg(tile.value).arg(logic.openNeighbors(i))
            : PuzzleLogic::label(tile));
        button->setEnabled(!tile.closed);
        button->setAccessibleName(QString("Ряд %1, столбец %2: %3")
            .arg(i / level.columns + 1).arg(i % level.columns + 1)
            .arg(PuzzleLogic::ruleName(tile)));
        const QString explanation = tile.closed ? "Клетка закрыта" : logic.reason(i);
        button->setToolTip(PuzzleLogic::ruleName(tile) + (explanation.isEmpty() ? QString() : "\n" + explanation));
        const bool adjacent = highlightedTile >= 0 && logic.adjacentTiles(highlightedTile).contains(i);
        const QString border = highlightedTile == i ? "#ffffff"
            : tile.primed ? "#f1d74a"
            : adjacent && !tile.closed ? "#67d8e6" : "#536078";
        button->setStyleSheet(tile.closed
            ? "QPushButton { background:#1b2230; border:1px dashed #354055; }"
            : QString("QPushButton { font-size:%4px; font-weight:700; color:%1; background:%2; border:2px solid %3; }"
                      "QPushButton:hover, QPushButton:focus { border:2px solid white; }")
                .arg(tile.rule == Rule::Normal ? "#ffffff" : "#101622", background(tile), border).arg(tileFontSize));
    }
    stats->setText(QString("Закрыто: %1/%2   ·   Ходы: %3")
        .arg(logic.cleared()).arg(level.tiles.size()).arg(logic.moves()));
    undoButton->setEnabled(logic.moves() > 0);
}

void PuzzleWindow::clickTile(int index)
{
    clockStarted = true;
    resumeClock();
    const QString reason = logic.moveError(index);
    if (!reason.isEmpty()) {
        if (logic.level().group == "Сложный") {
            penaltyMs += kHardLevelPenaltyMs;
            message->setText(reason + QString(" <b style=\"color:#eac477;\">Штраф: +%1 сек к времени.</b>")
                                                .arg(kHardLevelPenaltyMs / 1000));
            updateClock();
        } else message->setText(reason);
        return;
    }
    const Tile &target = logic.level().tiles[index];
    if (!target.closed && target.rule == Rule::DoubleTap && !target.primed) {
        if (!logic.prime(index)) {
            const QString primeReason = logic.moveError(index);
            if (logic.level().group == "Сложный") {
                penaltyMs += kHardLevelPenaltyMs;
                message->setText(primeReason + QString(" <b style=\"color:#eac477;\">Штраф: +%1 сек к времени.</b>")
                                                   .arg(kHardLevelPenaltyMs / 1000));
                updateClock();
            } else message->setText(primeReason);
            return;
        }
        message->setText(QString::fromUtf8("Плитка «Двойной клик» взведена — жми ещё раз, чтобы закрыть."));
        redraw();
        return;
    }
    logic.activate(index);
    if (logic.solved()) {
        pauseClock();
        QString error;
        QString recordNote;
        const int before = progress.records(logic.levelIndex() + 1).size();
        const bool saved = progress.complete(logic.levelIndex() + 1, &error);
        if (!progress.addRecord(logic.levelIndex() + 1, qMax<qint64>(1, elapsedMs()), &error)) {
            message->setText("Задачка решена, но результат не сохранён. " + error);
            refreshProgress();
            redraw();
            return;
        }
        const QVector<ProfileRecord> records = progress.records(logic.levelIndex() + 1);
        if (records.size() > before)
            recordNote = QString(" Новый личный рекорд: место %1 из %2.").arg(records.size()).arg(records.size());
        if (saved || records.size() > before)
            message->setText("Решено!" + recordNote + " Нажми «Следующая задачка» — сложность сохранится.");
        else message->setText("Задачка решена, но результат не сохранён. " + error);
        refreshProgress();
    } else message->setText("Верный ход. Продолжай или открой подсказку.");
    redraw();
}

qint64 PuzzleWindow::elapsedMs() const
{
    return previousElapsed + penaltyMs + (timer && timer->isActive() ? clock.elapsed() : 0);
}

void PuzzleWindow::updateClock()
{
    const qint64 ms = elapsedMs();
    timeLabel->setText(QString("Время %1:%2.%3").arg(ms / 60000)
        .arg(ms / 1000 % 60, 2, 10, QLatin1Char('0')).arg(ms / 100 % 10));
}

void PuzzleWindow::pauseClock()
{
    if (timer->isActive()) { previousElapsed += clock.elapsed(); timer->stop(); }
    updateClock();
}

void PuzzleWindow::resumeClock()
{
    if (clockStarted && !timer->isActive() && logic.levelIndex() >= 0 && !logic.solved()) {
        clock.start();
        timer->start();
    }
}

void PuzzleWindow::resetClock()
{
    timer->stop();
    previousElapsed = 0;
    penaltyMs = 0;
    clockStarted = false;
    updateClock();
}

bool PuzzleWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (!changingBoard && watched->property("tileIndex").isValid()) {
        const int index = watched->property("tileIndex").toInt();
        if (event->type() == QEvent::Enter && highlightedTile != index) {
            highlightedTile = index;
            redraw();
        } else if (event->type() == QEvent::Leave && highlightedTile == index) {
            highlightedTile = -1;
            redraw();
        }
    }
    return QMainWindow::eventFilter(watched, event);
}
