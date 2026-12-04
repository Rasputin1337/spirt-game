#pragma once
#include <QSet>
#include <QString>
#include <utility>

class ProgressStore {
public:
    explicit ProgressStore(QString filePath = {}) : filePath(std::move(filePath)) {}
    bool load(QString *error);
    bool complete(int level, QString *error);
    bool isComplete(int level) const { return completed.contains(level); }
    QString playerName() const { return name; }
    bool setPlayerName(const QString &value, QString *error);
    bool isWritable() const { return writable; }
    QString path() const;
private:
    bool save(QString *error) const;
    QSet<int> completed;
    QString filePath;
    QString name = "Гость";
    bool writable = true;
};
