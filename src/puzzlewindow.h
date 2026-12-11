#pragma once

#include "puzzlelogic.h"
#include "progressstore.h"
#include <QMainWindow>
#include <QElapsedTimer>

class QLabel;
class QGridLayout;
class QVBoxLayout;
class QStackedWidget;
class QPushButton;
class QTimer;
class QEvent;
class QResizeEvent;

class PuzzleWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit PuzzleWindow(QWidget *parent = nullptr, const QString &progressFile = {});
protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
private:
    void startLevel(int index);
    void restartLevel();
    void buildBoard();
    void resizeBoard();
    void showMenu();
    void redraw();
    void clickTile(int index);
    void refreshProgress();
    void showProfile();
    void resetClock();
    void pauseClock();
    void resumeClock();
    void updateClock();
    qint64 elapsedMs() const;
    PuzzleLogic logic;
    ProgressStore progress;
    QLabel *playerSummary;
    QLabel *storageWarning;
    QStackedWidget *pages;
    QWidget *menuPage;
    QWidget *gamePage;
    QVBoxLayout *levelList;
    QGridLayout *board;
    QLabel *title;
    QLabel *description;
    QLabel *message;
    QLabel *stats;
    QLabel *timeLabel;
    QTimer *timer;
    QElapsedTimer clock;
    qint64 previousElapsed = 0;
    qint64 penaltyMs = 0;
    bool clockStarted = false;
    int highlightedTile = -1;
    bool changingBoard = false;
    int tileFontSize = 18;
    QPushButton *undoButton;
    QVector<QPushButton *> levelButtons;
    QVector<QPushButton *> difficultyButtons;
};
