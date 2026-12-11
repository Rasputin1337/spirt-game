#include "progressstore.h"
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid()) return 1;
    const QString filePath = directory.path() + "/records.json";
    ProgressStore store(filePath);
    QString error;
    if (!store.load(&error) || !store.records(1).isEmpty()) return 2;

    if (!store.setPlayerName("Алексей", &error)) return 3;
    if (!store.addRecord(1, 25000, &error) || store.records(1).size() != 1) return 4;
    if (store.records(1).front().name != "Алексей" || store.records(1).front().ms != 25000) return 5;
    if (!store.records(2).isEmpty()) return 6;

    if (!store.setPlayerName("Анна", &error)) return 7;
    if (!store.addRecord(1, 9000, &error) || !store.addRecord(1, 60000, &error)) return 8;
    const QVector<ProfileRecord> top = store.records(1);
    if (top.size() != 3 || top[0].ms != 9000 || top[1].ms != 25000 || top[2].ms != 60000) return 9;
    if (top[0].name != "Анна" || top[1].name != "Алексей" || top[2].name != "Анна") return 10;

    for (int i = 0; i < 12; ++i)
        if (!store.addRecord(2, 30000 + i * 100, &error)) return 11;
    if (store.records(2).size() != 10 || store.records(2).front().ms != 30000) return 12;
    if (!store.addRecord(2, 100000, &error) || store.records(2).back().ms != 30900) return 13;
    if (!store.addRecord(2, 5000, &error) || store.records(2).front().ms != 5000
        || store.records(2).size() != 10) return 14;
    if (!store.records(3).isEmpty()) return 15;

    for (int i = 0; i < 3; ++i)
        if (!store.addRecord(3, 45000, &error) || store.records(3).size() != i + 1) return 16;
    if (store.records(3).front().name != store.playerName()) return 17;

    if (store.addRecord(1, 0, &error) || store.addRecord(1, -1, &error)
        || store.addRecord(3, 0, &error) || store.addRecord(0, 1, &error)
        || store.addRecord(4, 1, &error)) return 18;
    if (store.records(1).size() != 3 || store.records(2).size() != 10
        || store.records(3).size() != 3) return 19;

    if (!store.addRecord(1, 1000, nullptr) || store.records(1).size() != 4) return 20;

    ProgressStore reopened(filePath);
    if (!reopened.load(&error)) return 20;
    if (reopened.records(1).size() != 4 || reopened.records(1).front().ms != 1000
        || reopened.records(2).size() != 10 || reopened.records(3).size() != 3) return 21;
    if (reopened.records(1)[1].name != "Анна" || reopened.records(1)[2].name != "Алексей") return 22;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return 23;
    file.write("{\"version\":3,\"playerName\":\"Анна\",\"completed\":[1],"
               "\"records\":{\"1\":[{\"name\":\"Алексей\",\"ms\":5},"
               "{\"name\":\"Анна\",\"ms\":3},{\"name\":\"Борис\",\"ms\":4}]}}");
    file.close();
    ProgressStore unsorted(filePath);
    if (!unsorted.load(&error) || unsorted.records(1).size() != 3
        || unsorted.records(1)[0].ms != 3 || unsorted.records(1)[1].ms != 4
        || unsorted.records(1)[2].ms != 5) return 24;
    if (!unsorted.isComplete(1) || unsorted.playerName() != "Анна") return 25;

    QFile blocker(directory.path() + "/blocker");
    if (!blocker.open(QIODevice::WriteOnly)) return 26;
    blocker.write("x"); blocker.close();
    ProgressStore blocked(blocker.fileName() + "/p.json");
    blocked.load(&error);
    if (blocked.addRecord(1, 1000, &error) || error.isEmpty() || !blocked.records(1).isEmpty()) return 27;

    QTextStream(stdout) << "Records: top-10 order, truncation, per-level lists, rename, reload and write errors checked." << Qt::endl;
    return 0;
}
