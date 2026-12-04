#pragma once
#include <QSet>
#include <QString>

class ProgressStore {
public:
    explicit ProgressStore(QString filePath = {}) : filePath(std::move(filePath)) {}
    bool load(QString *error);
    bool complete(int level, QString *error);
    bool isComplete(int level) const { return completed.contains(level); }
    QString path() const;
private:
    bool save(QString *error) const;
    QSet<int> completed;
    QString filePath;
};
