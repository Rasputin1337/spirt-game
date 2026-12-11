#include "puzzlewindow.h"
#include <QApplication>
#include <QPushButton>
#include <QRect>
#include <QLabel>
#include <QRegularExpression>
#include <QLineEdit>
#include <QTimer>
#include <QEventLoop>
#include <QTemporaryDir>
#include "profiledialog.h"
#include <QFile>
#include <QKeyEvent>

static int runChecks(int argc, char **argv)
{
    QApplication app(argc, argv);
    QTemporaryDir storage;
    if (!storage.isValid()) return 20;
    PuzzleWindow window(nullptr, storage.path() + "/progress.json");
    if (app.arguments().contains("--compact")) window.resize(820, 700);
    window.show();
    QApplication::processEvents();
    if (!window.findChildren<QLineEdit *>().isEmpty()) return 30;
    auto *timer = window.findChild<QTimer *>("roundTimer");
    auto *timeLabel = window.findChild<QLabel *>("elapsedTime");
    if (!timer || !timeLabel || timer->isActive()) return 21;
    const auto args = app.arguments();
    const int menuPreview = args.indexOf("--menu-preview");
    if (menuPreview >= 0 && menuPreview + 1 < args.size())
        if (!window.grab().save(args[menuPreview + 1])) return 10;
    int difficulties = 0;
    for (auto *button : window.findChildren<QPushButton *>())
        difficulties += button->accessibleName().startsWith("Сложность:");
    if (difficulties != 3) return 11;
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->accessibleName() == "Сложность: Сложный") button->click();
    QApplication::processEvents();
    QVector<QPushButton *> cells;
    const int preview = args.indexOf("--preview");
    if (preview >= 0 && preview + 1 < args.size())
        if (!window.grab().save(args[preview + 1])) return 9;
    QVector<QRect> initial;
    QStringList original;
    for (int i = 0; i < 16; ++i) {
        auto *cell = window.findChild<QPushButton *>(QString("tile_%1").arg(i));
        if (!cell) return 1;
        if (cell->width() <= 120 || cell->height() <= 68) return 31;
        cells.append(cell);
        if (!window.rect().contains(QRect(cell->mapTo(&window, QPoint()), cell->size()))) return 29;
        original.append(cell->text());
        initial.append(QRect(cell->mapTo(&window, QPoint()), cell->size()));
    }
    const auto unchanged = [&] {
        for (int i = 0; i < cells.size(); ++i)
            if (QRect(cells[i]->mapTo(&window, QPoint()), cells[i]->size()) != initial[i]) return false;
        return true;
    };
    const auto waitForTick = [] {
        QEventLoop loop;
        QTimer::singleShot(300, &loop, &QEventLoop::quit);
        loop.exec();
    };
    const auto openProfile = [&]() -> ProfileDialog * {
        window.findChild<QPushButton *>("profileButton")->click();
        QApplication::processEvents();
        for (auto *dialog : window.findChildren<ProfileDialog *>())
            if (dialog->isVisible()) return dialog;
        return nullptr;
    };
    auto *profile = openProfile();
    if (!profile || timer->isActive()) return 40;
    auto *command = profile->findChild<QLineEdit *>("profileCommand");
    auto *execute = profile->findChild<QPushButton *>("profileExecute");
    command->setText("name Тестовый игрок");
    QKeyEvent enterCommand(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QApplication::sendEvent(command, &enterCommand);
    QApplication::processEvents();
    if (!profile->isVisible()) return 50;
    if (profile->findChild<QLabel *>("profilePlayerName")->text() != "Игрок: Тестовый игрок") return 41;
    QFile profileFile(storage.path() + "/progress.json");
    if (!profileFile.open(QIODevice::ReadOnly)) return 42;
    const QByteArray saved = profileFile.readAll(); profileFile.close();
    command->setText("profile extra"); execute->click();
    if (!profile->findChild<QLabel *>("profileFeedback")->text().contains("не принимает аргументы")) return 43;
    command->setText("profile"); execute->click();
    if (!profileFile.open(QIODevice::ReadOnly) || profileFile.readAll() != saved) return 44;
    profileFile.close();
    const int profilePreview = args.indexOf("--profile-preview");
    if (profilePreview >= 0 && profilePreview + 1 < args.size())
        if (!profile->grab().save(args[profilePreview + 1])) return 45;
    profile->reject();
    QApplication::processEvents();
    if (!window.findChild<QLabel *>("playerSummary")->text().contains("Тестовый игрок")) return 46;
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "Подсказка") button->click();
    QEvent enter(QEvent::Enter);
    QApplication::sendEvent(cells.first(), &enter);
    waitForTick();
    if (timer->isActive() || timeLabel->text() != "Время 0:00.0") return 22;
    for (auto *cell : cells)
        if (cell->text().contains("Последняя")) cell->click();
    QApplication::processEvents();
    waitForTick();
    if (!timer->isActive() || timeLabel->text() == "Время 0:00.0") return 23;
    if (!timeLabel->text().startsWith("Время 0:05")) return 54;
    for (auto *cell : cells)
        if (cell->text().contains("Последняя")) cell->click();
    QApplication::processEvents();
    if (!timeLabel->text().startsWith("Время 0:10")) return 55;
    profile = openProfile();
    if (!profile || timer->isActive()) return 47;
    const QString pausedTime = timeLabel->text();
    waitForTick();
    if (timeLabel->text() != pausedTime) return 48;
    profile->reject();
    QApplication::processEvents();
    if (!timer->isActive()) return 49;
    if (!unchanged()) return 2;
    int last = -1;
    for (int step = 0; step < 15; ++step) {
        for (auto *button : window.findChildren<QPushButton *>())
            if (button->text() == "Подсказка") button->click();
        QString hint;
        for (auto *label : window.findChildren<QLabel *>())
            if (label->objectName() == "message") hint = label->text();
        const auto match = QRegularExpression("ряд (\\d+), столбец (\\d+)").match(hint);
        if (!match.hasMatch()) return 5;
        const int index = (match.captured(1).toInt() - 1) * 4 + match.captured(2).toInt() - 1;
        last = index;
        // «Двойной клик»: первый клик взводит плитку, второй закрывает.
        for (int press = 0; press < 2 && cells[index]->isEnabled(); ++press) {
            cells[index]->click();
            QApplication::processEvents();
        }
        if (cells[index]->isEnabled() || !cells[index]->isVisible() || !unchanged()) return 3;
    }
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "Отменить") button->click();
    QApplication::processEvents();
    if (!cells[last]->isEnabled() || !unchanged()) return 4;
    window.findChild<QPushButton *>("restartButton")->click();
    QApplication::processEvents();
    for (int i = 0; i < cells.size(); ++i)
        if (cells[i]->text() != original[i] || !cells[i]->isEnabled()) return 6;
    waitForTick();
    if (timer->isActive() || timeLabel->text() != "Время 0:00.0") return 24;
    if (!unchanged()) return 7;
    // Clicking the already selected difficulty must not replace the current task.
    window.findChild<QPushButton *>("switchDifficulty_2")->click();
    for (int i = 0; i < cells.size(); ++i)
        if (cells[i]->text() != original[i]) return 8;
    // The next task must keep the difficulty and choose another task type.
    QString currentTitle;
    for (auto *label : window.findChildren<QLabel *>())
        if (label->objectName() == "heading" && label->isVisible()) currentTitle = label->text();
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "Следующая задачка") button->click();
    QString nextTitle;
    for (auto *label : window.findChildren<QLabel *>())
        if (label->objectName() == "heading" && label->isVisible()) nextTitle = label->text();
    if (!nextTitle.startsWith("Сложный ·") || nextTitle == currentTitle) return 12;
    window.findChild<QPushButton *>("switchDifficulty_1")->click();
    QApplication::processEvents();
    if (!window.findChild<QPushButton *>("switchDifficulty_1")->isChecked()
        || !window.findChild<QPushButton *>("tile_15")) return 32;
    window.findChild<QPushButton *>("switchDifficulty_0")->click();
    QApplication::processEvents();
    if (!window.findChild<QPushButton *>("tile_8") || window.findChild<QPushButton *>("tile_9")) return 13;
    if (!window.findChild<QPushButton *>("switchDifficulty_0")->isChecked()
        || window.findChild<QPushButton *>("switchDifficulty_1")->isChecked()
        || timer->isActive()) return 33;
    const int simplePreview = args.indexOf("--simple-preview");
    if (simplePreview >= 0 && simplePreview + 1 < args.size())
        if (!window.grab().save(args[simplePreview + 1])) return 34;
    // Finish a simple task and verify freeze on victory and resume on undo.
    const auto hintIndex = [&] {
        for (auto *button : window.findChildren<QPushButton *>())
            if (button->text() == "Подсказка") button->click();
        const auto text = window.findChild<QLabel *>("message")->text();
        auto match = QRegularExpression("ряд (\\d+), столбец (\\d+)").match(text);
        return match.hasMatch() ? (match.captured(1).toInt() - 1) * 3 + match.captured(2).toInt() - 1 : -1;
    };
    for (int step = 0; step < 9; ++step) {
        const int index = hintIndex();
        if (index < 0) return 25;
        window.findChild<QPushButton *>(QString("tile_%1").arg(index))->click();
    }
    if (timer->isActive()) return 26;
    const QString finishTime = timeLabel->text();
    waitForTick();
    if (timeLabel->text() != finishTime) return 27;
    if (!window.findChild<QLabel *>("message")->text().contains("Новый личный рекорд: место 1 из 1")) return 37;
    profile = openProfile();
    if (!profile) return 51;
    if (!profile->findChild<QLabel *>("profileProgress")->text().contains("Топ-10 по времени:")) return 52;
    if (!profile->findChild<QLabel *>("profileProgress")->text().contains("1. Тестовый игрок")) return 53;
    profile->reject();
    QApplication::processEvents();
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "Отменить") button->click();
    if (!timer->isActive()) return 28;
    auto *cell = window.findChild<QPushButton *>("tile_0");
    const QSize beforeResize = cell->size();
    window.resize(window.width() + 120, window.height() + 100);
    QApplication::processEvents();
    if (cell->width() < beforeResize.width() || cell->height() <= beforeResize.height()) return 35;
    for (int i = 0; i < 9; ++i) {
        auto *tile = window.findChild<QPushButton *>(QString("tile_%1").arg(i));
        if (!window.rect().contains(QRect(tile->mapTo(&window, QPoint()), tile->size()))) return 36;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const int result = runChecks(argc, argv);
    if (result) qWarning("Interface check failed at checkpoint %d", result);
    return result;
}
