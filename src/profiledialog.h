#pragma once

#include <QDialog>
#include "progressstore.h"

class QLabel;
class QLineEdit;

class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    explicit ProfileDialog(ProgressStore &store, QWidget *parent = nullptr);
    static QString formatTime(qint64 ms);
    static QString bestTimeLine(const ProgressStore &store, int level);
signals:
    void profileChanged();
private:
    void execute();
    void refresh();
    ProgressStore &store;
    QLabel *player;
    QLabel *summary;
    QLabel *feedback;
    QLineEdit *input;
};
