#include "puzzlewindow.h"
#include <QApplication>
#include <QPushButton>
#include <QRect>
#include <QLabel>
#include <QRegularExpression>
#include <QLineEdit>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    PuzzleWindow window;
    window.show();
    QApplication::processEvents();
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->accessibleName() == "Уровень 1: Жёлтые узлы") button->click();
    QApplication::processEvents();
    QVector<QPushButton *> cells;
    const auto args = app.arguments();
    const int preview = args.indexOf("--preview");
    if (preview >= 0 && preview + 1 < args.size())
        if (!window.grab().save(args[preview + 1])) return 9;
    QVector<QRect> initial;
    QStringList original;
    for (int i = 0; i < 16; ++i) {
        auto *cell = window.findChild<QPushButton *>(QString("tile_%1").arg(i));
        if (!cell) return 1;
        cells.append(cell);
        original.append(cell->text());
        initial.append(QRect(cell->mapTo(&window, QPoint()), cell->size()));
    }
    const auto unchanged = [&] {
        for (int i = 0; i < cells.size(); ++i)
            if (QRect(cells[i]->mapTo(&window, QPoint()), cells[i]->size()) != initial[i]) return false;
        return true;
    };
    for (auto *cell : cells)
        if (cell->text().contains("Последняя")) cell->click();
    QApplication::processEvents();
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
        cells[index]->click();
        QApplication::processEvents();
        if (cells[index]->isEnabled() || !cells[index]->isVisible() || !unchanged()) return 3;
    }
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "Отменить") button->click();
    QApplication::processEvents();
    if (!cells[last]->isEnabled() || !unchanged()) return 4;
    auto *input = window.findChild<QLineEdit *>();
    input->setText("restart");
    QMetaObject::invokeMethod(input, "returnPressed", Qt::DirectConnection);
    QApplication::processEvents();
    for (int i = 0; i < cells.size(); ++i)
        if (cells[i]->text() != original[i] || !cells[i]->isEnabled()) return 6;
    if (!unchanged()) return 7;
    input->setText("level 5");
    QMetaObject::invokeMethod(input, "returnPressed", Qt::DirectConnection);
    for (int i = 0; i < cells.size(); ++i)
        if (cells[i]->text() != original[i]) return 8;
    return 0;
}
