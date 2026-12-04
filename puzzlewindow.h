#pragma once

#include "puzzlelogic.h"
#include "progressstore.h"
#include <QMainWindow>

class QLabel;
class QGridLayout;
class QVBoxLayout;
class QStackedWidget;
class QLineEdit;
class QPushButton;

class PuzzleWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit PuzzleWindow(QWidget *parent = nullptr);
private:
    void startLevel(int index);
    void restartLevel();
    void buildBoard();
    void showMenu();
    void redraw();
    void clickTile(int index);
    void command();
    void refreshProgress();
    PuzzleLogic logic;
    ProgressStore progress;
    bool progressLoaded = false;
    QStackedWidget *pages;
    QWidget *menuPage;
    QWidget *gamePage;
    QVBoxLayout *levelList;
    QGridLayout *board;
    QLabel *title;
    QLabel *description;
    QLabel *message;
    QLabel *stats;
    QLineEdit *input;
    QPushButton *undoButton;
    QVector<QPushButton *> levelButtons;
};
