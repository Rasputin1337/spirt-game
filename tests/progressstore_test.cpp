#include "progressstore.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid()) return 1;
    const QString filePath = directory.path() + "/progress.json";
    ProgressStore store(filePath);
    QString error;
    if (!store.load(&error) || store.playerName() != "Гость" || !store.complete(2, &error)
        || !store.setPlayerName("Алексей Смирнов", &error)) return 2;
    ProgressStore restored(filePath);
    if (!restored.load(&error) || !restored.isComplete(2) || restored.isComplete(3)
        || restored.playerName() != "Алексей Смирнов") return 3;
    QFile file(store.path());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return 4;
    file.write("{\"version\":1,\"completed\":[99]}");
    file.close();
    if (restored.load(&error) || !restored.isComplete(2)) return 5;
    if (restored.setPlayerName("Новое имя", &error) || restored.complete(1, &error)) return 6;
    if (!file.open(QIODevice::ReadOnly) || file.readAll() != "{\"version\":1,\"completed\":[99]}") return 7;
    file.close();
    const QList<QByteArray> malformed{
        "not JSON", "[]", "{}", "{\"version\":1.5,\"completed\":[]}",
        "{\"version\":99,\"completed\":[]}", "{\"version\":2,\"completed\":[]}",
        "{\"version\":2,\"playerName\":17,\"completed\":[]}",
        "{\"version\":2,\"playerName\":\"<bad>\",\"completed\":[]}",
        "{\"version\":1,\"completed\":[1.5]}", "{\"version\":1,\"completed\":[\"2\"]}",
        "{\"version\":1,\"completed\":[0]}", QByteArray(65537, 'x')};
    for (const QByteArray &bytes : malformed) {
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(bytes) != bytes.size()) return 8;
        file.close();
        if (restored.load(&error) || error.isEmpty() || restored.isWritable()
            || restored.playerName() != "Алексей Смирнов" || !restored.isComplete(2)) {
            return 9;
        }
    }
    // Read a legacy profile, then upgrade it without losing progress.
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return 10;
    file.write("{\"version\":1,\"completed\":[1,3]}");
    file.close();
    if (!restored.load(&error) || !restored.isWritable() || restored.playerName() != "Гость"
        || !restored.isComplete(1) || !restored.isComplete(3)
        || !restored.setPlayerName("Анна", &error)) return 11;
    if (!file.open(QIODevice::ReadOnly)) return 12;
    const auto saved = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    if (saved.value("version").toInt() != 3 || saved.value("playerName").toString() != "Анна") return 13;
    if (restored.setPlayerName("!", &error) || restored.playerName() != "Анна") return 14;
    // Top-10 records: ordering, truncation, re-reading and validation of stored data.
    if (restored.addRecord(0, 1000, &error) || restored.addRecord(4, 1000, &error)
        || restored.addRecord(1, 0, &error) || restored.addRecord(1, -5, &error)) return 17;
    for (int i = 12; i >= 1; --i)
        if (!restored.addRecord(1, qint64(i) * 1000, &error)) return 18;
    QVector<ProfileRecord> top = restored.records(1);
    if (top.size() != 10 || top.front().ms != 1000 || top.back().ms != 10000) return 19;
    if (top.front().name != "Анна" || top[9].name != "Анна") return 20;
    if (!restored.records(2).isEmpty() || !restored.records(3).isEmpty()) return 21;
    ProgressStore withRecords(filePath);
    if (!withRecords.load(&error)) return 22;
    top = withRecords.records(1);
    if (top.size() != 10 || top.front().ms != 1000 || top.front().name != "Анна") return 23;
    if (!withRecords.addRecord(2, 500, &error) || withRecords.records(2).size() != 1) return 24;
    const QList<QByteArray> badRecords{
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":{\"x\":[]}}",
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":{\"4\":[]}}",
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":{\"1\":17}}",
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":{\"1\":[{\"ms\":100}]}}",
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":{\"1\":[{\"name\":\"<b>\"}]}",
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":{\"1\":[{\"name\":\"a\",\"ms\":0}]}}",
        "{\"version\":3,\"playerName\":\"Анна\",\"completed\":[],\"records\":\"no\"}"};
    for (const QByteArray &bytes : badRecords) {
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(bytes) != bytes.size()) return 25;
        file.close();
        if (withRecords.load(&error) || error.isEmpty()) return 26;
    }
    // A regular file in place of the parent directory forces a write error.
    const QString blockedParent = directory.path() + "/blocker";
    QFile blocker(blockedParent);
    if (!blocker.open(QIODevice::WriteOnly)) return 15;
    blocker.write("x"); blocker.close();
    ProgressStore blocked(blockedParent + "/profile.json");
    if (blocked.setPlayerName("Игрок", &error) || error.isEmpty() || blocked.playerName() != "Гость"
        || blocked.complete(1, &error) || blocked.isComplete(1)) return 16;
    return 0;
}
