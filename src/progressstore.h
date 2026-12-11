#pragma once
#include <QHash>
#include <QSet>
#include <QString>
#include <QtTypes>
#include <QVector>
#include <utility>

struct ProfileRecord {
    QString name;
    qint64 ms = 0;
};

inline constexpr int kMinDifficulty = 1;
inline constexpr int kMaxDifficulty = 3;
inline constexpr int kMaxRecordCount = 10;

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
    QVector<ProfileRecord> records(int level) const { return recordTimes.value(level); }
    bool addRecord(int level, qint64 ms, QString *error);
private:
    bool save(QString *error) const;
    QSet<int> completed;
    QHash<int, QVector<ProfileRecord>> recordTimes;
    QString filePath;
    QString name = "Гость";
    bool writable = true;
};
