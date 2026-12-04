#include "puzzlewindow.h"
#include <QApplication>
#include <QPushButton>
#include <QRect>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    PuzzleWindow window;
    window.show();
    QApplication::processEvents();
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->accessibleName() == "Уровень 2: Освободи жёлтую") button->click();
    QApplication::processEvents();
    QVector<QPushButton *> cells;
    QVector<QRect> initial;
    for (int i = 0; i < 9; ++i) {
        auto *cell = window.findChild<QPushButton *>(QString("tile_%1").arg(i));
        if (!cell) return 1;
        cells.append(cell);
        initial.append(QRect(cell->mapTo(&window, QPoint()), cell->size()));
    }
    const auto unchanged = [&] {
        for (int i = 0; i < cells.size(); ++i)
            if (QRect(cells[i]->mapTo(&window, QPoint()), cells[i]->size()) != initial[i]) return false;
        return true;
    };
    cells[4]->click(); // Error text must not shift the board either.
    QApplication::processEvents();
    if (!unchanged()) return 2;
    for (int index : {0, 1, 2, 3, 5, 6, 7, 8}) {
        cells[index]->click();
        QApplication::processEvents();
        if (cells[index]->isEnabled() || !cells[index]->isVisible() || !unchanged()) return 3;
    }
    for (auto *button : window.findChildren<QPushButton *>())
        if (button->text() == "Отменить") button->click();
    QApplication::processEvents();
    if (!cells[8]->isEnabled() || !unchanged()) return 4;
    return 0;
}
