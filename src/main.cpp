#include "puzzlewindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QCoreApplication::setOrganizationName("SpirtGame");
    QCoreApplication::setApplicationName("SpirtGamePuzzle");
    PuzzleWindow w;
    w.show();
    return QApplication::exec();
}
